#!/usr/bin/env python3
"""Run a SNES ROM headless in a libretro core; save screenshots and memory dumps.

Python standard library only. Needs a SNES libretro core, for example:
  git clone --depth 1 https://github.com/libretro/snes9x.git
  make -C snes9x/libretro          # -> snes9x_libretro.so (.dylib / .dll)

Example (press START at frames 60-63, then hold RIGHT):
  python3 run_rom.py --core snes9x_libretro.so --rom game.sfc --frames 240 \
      --press start:60-63 --press right:100-239 \
      --shot 50:title.png --shot 239:play.png --vram vram.bin --wram wram.bin

--scale 4 --crop 96,120,64,64 enlarges a part of every screenshot (x,y,width,height).
--diagnose explains why the picture may be black: CPU position, screen registers,
palette, VRAM, tilemap (needs the snes9x core; reads its save state).
--wav out.wav records the sound and prints its loudness (0 = silence).
--sram save.srm loads battery RAM before the run (if the file exists) and saves it after.
--sym game.sym --read NAME prints 16 bytes of WRAM at a symbol (repeatable).
"""
import array, argparse, ctypes as C, os, re, struct, sys, wave, zlib

BTN = dict(b=0, y=1, select=2, start=3, up=4, down=5, left=6, right=7, a=8, x=9, l=10, r=11)

class Game(C.Structure):
    _fields_ = [("path", C.c_char_p), ("data", C.c_void_p), ("size", C.c_size_t), ("meta", C.c_char_p)]

def png(path, w, h, rgb):
    raw = b"".join(b"\0" + rgb[y * w * 3:(y + 1) * w * 3] for y in range(h))
    ch = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                + ch(b"IDAT", zlib.compress(raw)) + ch(b"IEND", b""))

def state(core):
    """Split a snes9x save state into named blocks."""
    core.retro_serialize_size.restype = C.c_size_t
    n = core.retro_serialize_size(); b = C.create_string_buffer(n)
    core.retro_serialize(b, C.c_size_t(n)); d = b.raw; out = {}
    i = d.find(b"NAM:")
    while 0 <= i < n - 11 and d[i + 3:i + 4] == b":":
        name, size = d[i:i + 3], d[i + 4:i + 10]
        size = int.from_bytes(size[2:], "big") if size[:1] == b"-" else int(size)
        out[name.decode()] = d[i + 11:i + 11 + size]; i += 11 + size
    return out

def cpu(st):
    v = struct.unpack(">BB7H", st["REG"][:16])
    return dict(zip(("PB", "DB", "P", "A", "D", "S", "X", "Y", "PC"), v[:9]))

def oam_of(ppu):
    OAM_AT = 576 + 128 * 11 + 19
    # after CGDATA: 128 * (HPos16 VPos16 HFlip8 VFlip8 Name16 Priority8 Palette8 Size8), then 4 * u8,
    # OBJNameBase16 OBJNameSelect16 OBJSizeSelect8 OAMAddr16 SavedOAMAddr16 u8 u8 u8 OAMTileAddress16 OAMWriteRegister16
    return ppu[OAM_AT:OAM_AT + 544]

M7_AT = 576 + 128 * 11 + 19 + 544 + 26   # MatrixA..D, CentreX, CentreY as 16-bit

def diagnose(core, sym, rom):
    pcs, st = {}, None
    for _ in range(8):
        core.retro_run(); st = state(core)
        r = cpu(st); k = (r["PB"], r["PC"]); pcs[k] = pcs.get(k, 0) + 1
    io, vram = st["FIL"], st["VRA"]
    cg = struct.unpack(">256H", st["PPU"][64:576])
    labels = []
    if sym:
        for line in open(sym, errors="replace"):
            m = re.match(r"(?:[0-9a-fA-F]{2})?([0-9a-fA-F]{2}):?([0-9a-fA-F]{4}) (\S+)$", line.strip())
            if m and int(m[2], 16) >= 0x8000: labels.append((int(m[1], 16) & 0x7F, int(m[2], 16), m[3]))
        labels.sort()
    def near(b, p):
        c = [l for l in labels if l[0] == b & 0x7F and l[1] <= p]
        return f" ({c[-1][2]}+${p - c[-1][1]:X})" if c else ""
    out, bad = [], []
    print("--- diagnosis (sampled at the end of 8 further frames)")
    print("CPU at  " + ", ".join(f"${b:02X}:{p:04X}{near(b, p)} x{n}" for (b, p), n in pcs.items()))
    print("regs    " + " ".join(f"{k}=${v:04X}" for k, v in r.items() if k not in ("PB", "PC"))
          + (" EMULATION MODE" if r["P"] & 0x100 else ""))
    at = lambda b, p: rom[((b & 0x7F) * 0x8000 + (p & 0x7FFF)) % len(rom)] if p >= 0x8000 else None
    if any(p < 0x8000 and b & 0x7F < 0x40 or b in (0x7E, 0x7F) for b, p in pcs):
        bad.append("CPU is executing outside ROM: crashed (wrong register width, bad jsr/rts pairing, null vector or stack damage)")
    hdr = 0x7FC0 if len(rom) < 0x10000 or rom[0x7FD5] & 0x2F == 0x20 else 0xFFC0
    brk = struct.unpack_from("<H", rom, hdr + 0x26)[0]
    rst = struct.unpack_from("<H", rom, hdr + 0x3C)[0]
    if brk >= 0x8000 and at(0, brk) != 0x40 and all(b & 0x7F == 0 and 0 <= p - brk < 0x40 for b, p in pcs):
        bad.append("CPU is parked in the BRK handler: it ran into $00 bytes. Check register widths, jsr across banks, push/pull balance")
    if rst < 0x8000: bad.append(f"RESET vector is ${rst:04X}: a real console cannot start, even if this emulator shows a picture")
    if r["P"] & 0x100: bad.append("CPU is still in emulation mode: clc/xce was never reached")
    if not 0x100 <= r["S"] <= 0x1FFF: bad.append(f"stack pointer ${r['S']:04X} is outside $0100-$1FFF: unbalanced push/pull or never set")
    ini, mode, tm, nmi = io[0x2100], io[0x2105], io[0x212C], io[0x4200]
    print(f"$2100={ini:02X} (forced blank {'ON' if ini & 0x80 else 'off'}, brightness {ini & 15})  $2105={mode:02X} (mode {mode & 7})"
          f"  $212C={tm:02X} (main screen {tm & 31:05b}: OBJ,BG4..BG1)  $4200={nmi:02X} (NMI {'on' if nmi & 0x80 else 'OFF'})")
    if ini & 0x80: bad.append("forced blank is still on: the CPU never reached 'screen on', or turned it off again")
    elif not ini & 15: bad.append("brightness is 0")
    wai = any(at(b, p) == 0xCB or at(b, p - 1) == 0xCB for b, p in pcs)
    if wai and not nmi & 0x80: bad.append("CPU sits at 'wai' but NMI is disabled in $4200: it never wakes up")
    print(f"CGRAM   {sum(1 for c in cg if c)}/256 colours are not black; colour 0 = ${cg[0]:04X}")
    if not any(cg): bad.append("palette is all black: CGRAM was never written")
    print(f"VRAM    {sum(1 for v in vram if v)} of 65536 bytes are not zero")
    if not any(vram) and tm & 31: bad.append("VRAM is empty: uploads did not arrive (DMA setup, or written while the screen was on)")
    hdma(io, st["DMA"], rom, st.get("RAM", b""), bad)
    if mode & 7 == 7: mode7(io, vram, st["PPU"], cg, tm, bad)
    if mode & 7 in (5, 6) and tm & 3 != io[0x212D] & 3:
        bad.append(f"mode {mode & 7} takes every second column from the sub screen: $212D={io[0x212D]:02X} must enable the same layers as $212C")
    if mode & 7 in (2, 4, 6):
        o = (io[0x2109] & 0xFC) << 8 & 0x7FFF; rows = 1 if mode & 7 == 4 else 2
        tab = struct.unpack_from(f"<{32 * rows}H", vram + vram, o * 2); on = [sum(1 for e in tab if e & b) for b in (0x2000, 0x4000)]
        print(f"offset table ${o:04X} (map address of BG3, scroll of BG3 = 0 assumed): {on[0]} entries for BG1, {on[1]} for BG2")
        if not any(on): bad.append(f"mode {mode & 7} has an offset table at the BG3 map address ${o:04X}, but no entry has bit 13 or 14: nothing moves")
    words = {}
    bpp = {0: (2, 2, 2, 2), 1: (4, 4, 2), 2: (4, 4), 3: (8, 4), 4: (8, 2), 5: (4, 2), 6: (4,)}.get(mode & 7, ())
    shown = 0
    for n, depth in enumerate(bpp):
        if not tm >> n & 1: continue
        shown += 1
        sc = io[0x2107 + n]; mp = (sc & 0xFC) << 8 & 0x7FFF
        ch = (io[0x210B + n // 2] >> (4 * (n & 1)) & 15) << 12 & 0x7FFF
        ents = struct.unpack_from("<1024H", vram + vram, mp * 2)
        size = depth * 8; used = {e & 1023 for e in ents}
        solid = sum(1 for t in used if any(vram[(ch * 2 + t * size + k) & 0xFFFF] for k in range(size)))
        print(f"BG{n + 1}     map ${mp:04X}, tiles ${ch:04X} (word), {depth}bpp: {len(used)} different tiles in the first screen, {solid} with pixels")
        words[n] = (mp, {(ch + t * depth * 4 + k) & 0x7FFF for t in used for k in range(0, depth * 4, 8)}, solid)
        cols, stp = set(), 1 << depth
        for e in set(ents):
            base = 0 if depth == 8 else (e >> 10 & 7) * stp + (n * 32 if mode & 7 == 0 else 0)
            t = bytes(vram[(ch * 2 + (e & 1023) * size + k) & 0xFFFF] for k in range(size))
            for y in range(8):
                for x in range(8):
                    v = sum((t[(q >> 1) * 16 + y * 2 + (q & 1)] >> x & 1) << q for q in range(depth))
                    if v: cols.add(base + v)
        if solid and cols and not any(cg[c & 255] for c in cols):
            bad.append(f"BG{n + 1}: tiles are present, but every colour they use is black in CGRAM ({min(cols)}-{max(cols)})")
        if not solid: bad.append(f"BG{n + 1}: every tile used by its map is blank: check $21{7 + n:02X}, $210{'B' if n < 2 else 'C'} against the upload addresses")
    for n, (_, tl, solid) in words.items():
        for m, (mp, _, _) in words.items():
            if solid and any(mp <= w < mp + 0x400 for w in tl):
                bad.append(f"BG{n + 1} uses tiles that lie on the map of BG{m + 1} (${mp:04X}): the two overlap in VRAM")
    if tm & 16:
        ob = io[0x2101]; print(f"OBJ     $2101={ob:02X}, tiles ${(ob & 7) << 13 & 0x7FFF:04X} (word)")
        oam = oam_of(st["PPU"]); vis = []
        for i in range(128):
            x, y, t, at_ = oam[i * 4:i * 4 + 4]; hi = oam[512 + i // 4] >> (i % 4 * 2)
            x -= 256 * (hi & 1)
            if y < 224 and -64 < x: vis.append((i, x, y, t | (at_ & 1) << 8, at_ >> 4 & 3, at_ >> 1 & 7, "large" if hi & 2 else "small"))
        print(f"        {len(vis)} sprites on screen" + ("" if not vis else ": " + "; ".join("#%d x%d y%d tile%d prio%d pal%d %s" % v for v in vis[:12]) + (" ..." if len(vis) > 12 else "")))
        big = (16, 32, 64, 32, 64, 64, 64, 32)[ob >> 5]; ghost = [i for i in range(128) if oam[i * 4 + 1] == 240 and oam[512 + i // 4] >> (i % 4 * 2) & 2 and not oam[512 + i // 4] >> (i % 4 * 2) & 1]
        if big > 16 and ghost: bad.append(f"sprite #{ghost[0]} is hidden at Y=240 but is still {big} pixels large: its lower part appears at the top of the screen. Hide at Y=224 (32 pixels), or switch it to the small size")
        if mode & 7 == 7 and vis and all(v[4] == 0 for v in vis): bad.append("mode 7: all sprites have priority 0 and are hidden behind BG1: use 1-3")
    if not tm & 31 and not cg[0]: bad.append("no layer is enabled in $212C and the backdrop is black")
    print("VERDICT " + ("\n        ".join(bad) if bad else "nothing obviously wrong; look at the screenshot and at the VRAM"))

def hdma(io, dma, rom, ram, bad):
    """List the active HDMA channels and walk their tables."""
    en = io[0x420C]; wt = set(range(0x0D, 0x15)) | set(range(0x1B, 0x21)); hi = len(rom) > 0x8000 and rom[0x7FD5] & 0x2F != 0x20
    def rd(b, a):
        if b in (0x7E, 0x7F) or b & 0x7F < 0x40 and a < 0x2000:
            a = a + (0x10000 if b == 0x7F else 0); return ram[a] if a < len(ram) else 0
        return rom[(((b & 0x3F) << 16 | a) if hi else (b & 0x7F) * 0x8000 + (a & 0x7FFF)) % len(rom)]
    for c in range(8):
        if not en >> c & 1: continue
        d = dma[c * 19:c * 19 + 19]; ind, md, reg, a, bank = d[1], d[5] & 7, d[6], d[7] << 8 | d[8], d[9]
        pat = ((0,), (0, 1), (0, 0), (0, 0, 1, 1), (0, 1, 2, 3), (0, 1, 0, 1), (0, 0), (0, 0, 1, 1))[md]; n = 2 if ind else len(pat)
        lines, parts, p = 0, [], a
        while lines < 224 and len(parts) < 300:
            k = rd(bank, p)
            if not k: break
            cnt = k & 127 or 128; rep = k > 128 and not ind; parts.append((lines, cnt, k > 128, bytes(rd(bank, p + 1 + i) for i in range(n)))); p += 1 + n * (cnt if rep else 1); lines += cnt
        print(f"HDMA {c}  $21{reg:02X} mode {md}{' indirect' if ind else ''}, table ${bank:02X}:{a:04X}: " + "; ".join(f"line {l} {'every line' if q else 'hold'} x{k} = {b.hex(' ')}" for l, k, q, b in parts[:4]) + (f" ... {len(parts)} entries" if len(parts) > 4 else "") + f"; ends at line {min(lines, 224)}")
        if not parts: bad.append(f"HDMA {c}: the table at ${bank:02X}:{a:04X} starts with 0: nothing is transferred (wrong address or bank?)")
        if p > 0xFFFF: bad.append(f"HDMA {c}: the table crosses the end of bank ${bank:02X}; HDMA wraps inside the bank")
        if any((reg + x) in wt for x in pat) and md not in (2, 3, 6, 7): bad.append(f"HDMA {c}: $21{reg:02X} must be written twice (low, high): use transfer mode 2 (one register) or 3 (two registers), not {md}")

def mode7(io, vram, ppu, cg, tm, bad):
    a, b, c, d, cx, cy = struct.unpack_from(">6h", ppu, M7_AT); ext = io[0x2133] & 0x40
    print(f"MODE 7  A={a / 256:.3f} B={b / 256:.3f} C={c / 256:.3f} D={d / 256:.3f} (map pixels per screen pixel), centre {cx},{cy}, $211A={io[0x211A]:02X}, EXTBG {'on' if ext else 'off'}")
    used = set(vram[0:0x8000:2]); px = {vram[(t * 64 + k) * 2 + 1] for t in used for k in range(64)} - {0}
    print(f"        {len(used)} tiles in the map, {len(px)} colours in their pixels")
    if not tm & (3 if ext else 1): bad.append("mode 7: BG1 is not enabled in $212C")
    if not px: bad.append("mode 7: every tile in the map is blank. Map = low bytes and pixels = high bytes of VRAM words $0000-$3FFF")
    elif not any(cg[v] for v in px): bad.append("mode 7: every colour the tiles use is black in CGRAM")
    if not io[0x420C] & 0xFF and max(map(abs, (a, b, c, d))) >= 16 * 256:
        bad.append("mode 7: a matrix value is very large. $211B/$211C are also the multiplier: calculate first, write the matrix last")
    if io[0x420C] == 0 and a * d == b * c: bad.append("mode 7: the matrix is zero or flat: write $211B-$211E (low byte, then high byte)")

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--core", required=True); ap.add_argument("--rom", required=True)
    ap.add_argument("--frames", type=int, default=120)
    ap.add_argument("--press", action="append", default=[], metavar="BTN:FROM-TO")
    ap.add_argument("--shot", action="append", default=[], metavar="FRAME:FILE.png")
    ap.add_argument("--scale", type=int, default=1); ap.add_argument("--crop", metavar="X,Y,W,H")
    ap.add_argument("--vram"); ap.add_argument("--wram")
    ap.add_argument("--diagnose", action="store_true")
    ap.add_argument("--wav"); ap.add_argument("--sram")
    ap.add_argument("--sym"); ap.add_argument("--read", action="append", default=[])
    a = ap.parse_args()

    presses = []
    for p in a.press:
        n, r = p.split(":"); lo, _, hi = r.partition("-")
        n = n.lower(); presses.append((BTN[n.removeprefix("2p-")], int(lo), int(hi or lo), int(n.startswith("2p-"))))   # 2p-right:80-99 = the second controller
    shots = {}
    for s in a.shot:
        n, f = s.split(":", 1); shots[int(n)] = f
    late = [n for n in shots if n >= a.frames]
    if late:
        ap.error(f"--shot frame {late[0]} is not below --frames {a.frames}")

    core = C.CDLL(a.core)
    st = dict(frame=0, fmt=0, img=None)
    ENV = C.CFUNCTYPE(C.c_bool, C.c_uint, C.c_void_p)
    VID = C.CFUNCTYPE(None, C.c_void_p, C.c_uint, C.c_uint, C.c_size_t)
    AUD = C.CFUNCTYPE(None, C.c_int16, C.c_int16)
    AUB = C.CFUNCTYPE(C.c_size_t, C.c_void_p, C.c_size_t)
    POL = C.CFUNCTYPE(None)
    INP = C.CFUNCTYPE(C.c_int16, C.c_uint, C.c_uint, C.c_uint, C.c_uint)

    def env(cmd, data):
        if cmd == 10:                                   # SET_PIXEL_FORMAT
            st["fmt"] = C.cast(data, C.POINTER(C.c_int))[0]; return True
        return False                                    # core falls back to its defaults
    def video(d, w, h, pitch):
        if d and st["frame"] in shots:
            st["img"] = (w, h, pitch, C.string_at(d, pitch * h))
    pcm = array.array("h")
    def audio(d, n):
        if a.wav: pcm.frombytes(C.string_at(d, n * 4))
        return n
    def inp(port, dev, idx, bid):
        on = [b for b, lo, hi, who in presses if who == port and lo <= st["frame"] <= hi]
        return sum(1 << b for b in on) if bid == 256 else int(bid in on)
    cbs = [ENV(env), VID(video), AUD(lambda l, r: None), AUB(audio), POL(lambda: None), INP(inp)]
    for name, cb in zip(("environment", "video_refresh", "audio_sample", "audio_sample_batch",
                         "input_poll", "input_state"), cbs):
        getattr(core, "retro_set_" + name)(cb)
    core.retro_init()
    rom = open(a.rom, "rb").read(); buf = C.create_string_buffer(rom, len(rom))
    core.retro_load_game.restype = C.c_bool
    if not core.retro_load_game(C.byref(Game(a.rom.encode(), C.cast(buf, C.c_void_p), len(rom), None))):
        sys.exit("core refused the ROM")

    core.retro_get_memory_data.restype = C.c_void_p; core.retro_get_memory_size.restype = C.c_size_t
    if a.sram and os.path.exists(a.sram):
        sv = open(a.sram, "rb").read()[:core.retro_get_memory_size(0)]
        if sv: C.memmove(core.retro_get_memory_data(0), sv, len(sv))
    for f in range(a.frames):
        st["frame"] = f; st["img"] = None
        core.retro_run()
        if f in shots:
            if not st["img"]: print(f"frame {f}: no picture"); continue
            w, h, pitch, d = st["img"]; out = bytearray(); cols = {}
            for y in range(h):
                if st["fmt"] == 1:
                    row = struct.unpack_from(f"<{w}I", d, y * pitch)
                    px = [((v >> 16) & 255, (v >> 8) & 255, v & 255) for v in row]
                else:
                    row = struct.unpack_from(f"<{w}H", d, y * pitch)
                    g = (lambda v: ((v >> 11) << 3, ((v >> 5) & 63) << 2, (v & 31) << 3)) if st["fmt"] == 2 \
                        else (lambda v: ((v >> 10 & 31) << 3, (v >> 5 & 31) << 3, (v & 31) << 3))
                    px = [g(v) for v in row]
                for p in px: out += bytes(p); cols[p] = cols.get(p, 0) + 1
            cx, cy, cw, ch_ = map(int, a.crop.split(",")) if a.crop else (0, 0, w, h)
            cw, ch_ = min(cw, w - cx), min(ch_, h - cy); big = bytearray()
            if cw < 1 or ch_ < 1: ap.error("--crop is outside the picture")
            for y in range(cy, cy + ch_):
                line = b"".join(bytes(out[(y * w + x) * 3:(y * w + x) * 3 + 3]) * a.scale for x in range(cx, cx + cw)); big += line * a.scale
            png(shots[f], cw * a.scale, ch_ * a.scale, bytes(big))
            top = sorted(cols.items(), key=lambda c: -c[1])[:8]
            print(f"frame {f}: {shots[f]} {w}x{h} top colours " + ", ".join("%s x%d" % c for c in top))

    if a.diagnose:
        st["frame"] = a.frames; diagnose(core, a.sym, rom)
    if a.wav:
        with wave.open(a.wav, "wb") as wv:
            wv.setnchannels(2); wv.setsampwidth(2); wv.setframerate(32000); wv.writeframes(pcm.tobytes())
        per = len(pcm) // max(a.frames, 1); lv = [max(map(abs, pcm[i:i + per * 10]), default=0) for i in range(0, len(pcm), max(per * 10, 1))]
        print("WAV ->", a.wav, "peak per 10 frames:", *lv)
    if a.sram:
        n = core.retro_get_memory_size(0)
        if n: open(a.sram, "wb").write(C.string_at(core.retro_get_memory_data(0), n)); print("SRAM ->", a.sram, n, "bytes")
        else: print("SRAM: the ROM header declares none")
    mem = lambda i: C.string_at(core.retro_get_memory_data(i), core.retro_get_memory_size(i))
    if a.vram: open(a.vram, "wb").write(mem(3)); print("VRAM ->", a.vram, "(byte offset = word address * 2)")
    if a.wram: open(a.wram, "wb").write(mem(2)); print("WRAM ->", a.wram, "(offset 0 = $7E:0000)")
    if a.read:
        if not a.sym: sys.exit("--read needs --sym")
        syms = {}
        for line in open(a.sym, errors="replace"):
            m = re.match(r"(?:[0-9a-fA-F]{2})?([0-9a-fA-F]{2}):?([0-9a-fA-F]{4}) (\S+)", line)
            if m: syms[m[3]] = (int(m[1], 16), int(m[2], 16))
        w = mem(2)
        for n in a.read:
            # file-level statics are named tccs_<file>.asm_<name> by 816-tcc
            hit = syms.get(n) or next((v for k, v in syms.items()
                                       if k.startswith("tccs_") and k.endswith("_" + n)), None)
            if not hit: print(n, "not found in", a.sym); continue
            b, o = hit
            if b in (0x7E, 0x7F) or (b == 0 and o < 0x2000):
                off = o + (0x10000 if b == 0x7F else 0)
                print(f"{n} @{b:02X}:{o:04X} =", w[off:off + 16].hex(" "))
            else: print(f"{n} @{b:02X}:{o:04X} is not in WRAM")

if __name__ == "__main__":
    main()
