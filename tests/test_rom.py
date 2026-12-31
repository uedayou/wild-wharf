#!/usr/bin/env python3
"""Automated tests for a SNES ROM: scripted input, checks on variables, picture, text, sound.

  python3 test_rom.py tests.json --core snes9x_libretro.so
  python3 test_rom.py tests.json --core ... --power-on all     repeat with different power-on RAM
  python3 test_rom.py tests.json --core ... --core2 bsnes_libretro.so   compare with a second emulator
  python3 test_rom.py tests.json --core ... --against old.sfc  which screenshots changed since old.sfc
  python3 test_rom.py tests.json --core ... --update-golden    save the reference pictures (look at them first!)

tests.json (paths are relative to it):
  {"rom": "game.sfc", "sym": "game.sym", "tests": [
     {"name": "walks right", "frames": 200, "press": ["right:80-199"], "shots": [70, 199],
      "checks": ["v('px',199,'s16') > v('px',79,'s16')", "max_of('lag',80,199) == 0"]}]}

A check is one Python-like expression that must be true. "frame" counts from 0.
  v(name, frame, type='u16')     variable; u8 s8 u16 s16 u32; 'enemyX[2]' and '$7E2000' also work
  max_of / min_of(name, from, to, type='u16')     over every frame of the range
  colors(frame)                  number of different colours (1 = blank screen)
  pixel(frame, x, y)             'RRGGBB'
  diff(frame1, frame2)           number of different pixels
  text(frame, map_word_address, first_tile=0)     tilemap as text; tile first_tile = space
  sprites(frame)                 number of sprites on screen
  peak(from, to)                 loudest sample (0 = silence)
  golden(frame, 'file.png')      different pixels compared with a saved reference
Every test also fails if the CPU crashes. Exit code: 0 all passed, 1 failure, 2 usage or setup error.
Results and one contact sheet per test go to --out (default: test_out next to tests.json).
Python standard library only; needs run_rom.py in the same folder.
"""
import argparse, array, ast, ctypes as C, json, operator, os, random, re, struct, subprocess, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import run_rom as R

FMT = dict(u8="<B", s8="<b", u16="<H", s16="<h", u32="<I", s32="<i")

def load_syms(path):
    out = {}
    for l in open(path, errors="replace"):
        m = re.match(r"(?:[0-9a-fA-F]{2})?([0-9a-fA-F]{2}):?([0-9a-fA-F]{4}) (\S+)", l)
        if m: out[m[3]] = (int(m[1], 16), int(m[2], 16))
    return out

def address(name, typ, syms):
    m = re.fullmatch(r"(\$[0-9A-Fa-f]{6}|[\w.@]+)(?:\[(\d+)\])?", name)
    if not m: raise ValueError(f"cannot read variable name {name!r}")
    if m[1][0] == "$": b, o = int(m[1][1:3], 16), int(m[1][3:], 16)
    else:
        hit = syms.get(m[1]) or next((v for k, v in syms.items() if k.startswith("tccs_") and k.endswith("_" + m[1])), None)
        if not hit: raise ValueError(f"variable {m[1]!r} is not in the symbol file")
        b, o = hit
    if not (b in (0x7E, 0x7F) or b & 0x7F < 0x40 and o < 0x2000): raise ValueError(f"{name} at ${b:02X}:{o:04X} is not in WRAM")
    return o + (0x10000 if b == 0x7F else 0) + int(m[2] or 0) * struct.calcsize(FMT[typ])

# ---------------------------------------------------------------- expressions
OPS = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul, ast.FloorDiv: operator.floordiv, ast.Mod: operator.mod,
       ast.BitAnd: operator.and_, ast.BitOr: operator.or_, ast.RShift: operator.rshift, ast.LShift: operator.lshift,
       ast.Eq: operator.eq, ast.NotEq: operator.ne, ast.Lt: operator.lt, ast.LtE: operator.le, ast.Gt: operator.gt, ast.GtE: operator.ge,
       ast.In: lambda a, b: a in b, ast.NotIn: lambda a, b: a not in b}
def evaluate(node, fn, log):
    E = lambda n: evaluate(n, fn, log)
    if isinstance(node, ast.Expression): return E(node.body)
    if isinstance(node, ast.Constant): return node.value
    if isinstance(node, ast.UnaryOp): v = E(node.operand); return not v if isinstance(node.op, ast.Not) else -v
    if isinstance(node, ast.BoolOp): vs = [E(v) for v in node.values]; return all(vs) if isinstance(node.op, ast.And) else any(vs)
    if isinstance(node, ast.BinOp): return OPS[type(node.op)](E(node.left), E(node.right))
    if isinstance(node, ast.Compare):
        l = E(node.left)
        for o, r in zip(node.ops, node.comparators):
            r = E(r)
            if not OPS[type(o)](l, r): return False
            l = r
        return True
    if isinstance(node, ast.Call) and isinstance(node.func, ast.Name) and node.func.id in fn:
        v = fn[node.func.id](*[E(x) for x in node.args]); log.append(f"{ast.unparse(node)} = {v!r}"[:200]); return v
    raise ValueError(f"not allowed in a check: {ast.unparse(node)}")

def calls(expr):
    for n in ast.walk(ast.parse(expr, mode="eval")):
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name):
            yield n.func.id, [ast.literal_eval(x) for x in n.args]

# ---------------------------------------------------------------- pictures
def read_png(path):
    d = open(path, "rb").read(); i, idat = 8, b""
    while i < len(d):
        n, t = struct.unpack(">I4s", d[i:i + 8]); c = d[i + 8:i + 8 + n]; i += 12 + n
        if t == b"IHDR": w, h = struct.unpack(">II", c[:8])
        if t == b"IDAT": idat += c
    raw = zlib.decompress(idat); s = w * 3 + 1
    if len(raw) != s * h or any(raw[y * s] for y in range(h)): raise ValueError(f"{path}: use only PNG files written by --update-golden")
    return w, h, b"".join(raw[y * s + 1:(y + 1) * s] for y in range(h))
GL = ["111101101101111", "010110010010111", "111001111100111", "111001111001111", "101101111001001",
      "111100111001111", "111100111101111", "111001001010010", "111101111101111", "111101111001111"]
def sheet(path, items, cols=3):
    cw, chh = 260, 240; rows = -(-len(items) // cols); W, H = cw * min(cols, len(items)), chh * rows
    buf = bytearray(b"\x40\x00\x40" * (W * H))
    for k, (f, (w, h, px)) in enumerate(items):
        ox, oy = k % cols * cw, k // cols * chh
        for y in range(min(h, 224)): buf[((oy + 14 + y) * W + ox) * 3:((oy + 14 + y) * W + ox + min(w, 256)) * 3] = px[y * w * 3:(y * w + min(w, 256)) * 3]
        for i, ch in enumerate(str(f)):
            for p, bit in enumerate(GL[int(ch)]):
                if bit == "1":
                    for sy in (0, 1):
                        a = ((oy + 2 + p // 3 * 2 + sy) * W + ox + 2 + i * 8 + p % 3 * 2) * 3; buf[a:a + 6] = b"\xff" * 6
    R.png(path, W, H, bytes(buf))
def npix(a, b):
    if a[:2] != b[:2]: return max(a[0] * a[1], b[0] * b[1])
    return sum(a[2][i:i + 3] != b[2][i:i + 3] for i in range(0, len(a[2]), 3)) if a[2] != b[2] else 0
def npix_mapped(a, b, near=0):
    """Different pixels when both emulators may use slightly different RGB values."""
    if a[:2] != b[:2]: return max(a[0] * a[1], b[0] * b[1])
    A = [a[2][i:i + 3] for i in range(0, len(a[2]), 3)]; B = [b[2][i:i + 3] for i in range(0, len(b[2]), 3)]
    if near:                        # hi-res: one emulator mixes the two halves of a pixel, the other does not
        return sum(max(abs(i - j) for i, j in zip(x, y)) > near for x, y in zip(A, B))
    cnt = {}
    for p in zip(A, B): cnt[p] = cnt.get(p, 0) + 1
    def one_way(k):                 # pixels left over when each colour maps to its usual partner
        best = {}
        for p, n in cnt.items(): best[p[k]] = max(best.get(p[k], 0), n)
        return len(A) - sum(best.values())
    return max(one_way(0), one_way(1))      # both ways, or a blank screen would match anything

# ---------------------------------------------------------------- one emulator run (own process)
def worker():
    job = json.load(sys.stdin); core = C.CDLL(job["core"]); st = dict(f=0, fmt=0, img=None)
    ENV = C.CFUNCTYPE(C.c_bool, C.c_uint, C.c_void_p); VID = C.CFUNCTYPE(None, C.c_void_p, C.c_uint, C.c_uint, C.c_size_t)
    AUD = C.CFUNCTYPE(None, C.c_int16, C.c_int16); AUB = C.CFUNCTYPE(C.c_size_t, C.c_void_p, C.c_size_t)
    POL = C.CFUNCTYPE(None); INP = C.CFUNCTYPE(C.c_int16, C.c_uint, C.c_uint, C.c_uint, C.c_uint)
    hires = []; pic, need, pcm, marks = {}, set(job["pics"]), array.array("h"), []
    def env(cmd, data):
        if cmd == 10: st["fmt"] = C.cast(data, C.POINTER(C.c_int))[0]; return True
        return False
    def video(d, w, h, pitch):
        if d and st["f"] in need: st["img"] = (w, h, pitch, C.string_at(d, pitch * h))
    press = []
    for p in job["press"]:
        n, r = p.split(":"); lo, _, hi = r.partition("-"); n = n.lower(); press.append((R.BTN[n.removeprefix("2p-")], int(lo), int(hi or lo), int(n.startswith("2p-"))))   # 2p-right:80-99 = the second controller
    def inp(port, dev, idx, bid):
        on = {b for b, lo, hi, who in press if who == port and lo <= st["f"] <= hi}
        return sum(1 << b for b in on) if bid == 256 else int(bid in on)
    def audio(d, n): pcm.frombytes(C.string_at(d, n * 4)); return n
    def audio1(l, r): pcm.append(l); pcm.append(r)
    cbs = [ENV(env), VID(video), AUD(audio1), AUB(audio), POL(lambda: None), INP(inp)]
    for n, cb in zip(("environment", "video_refresh", "audio_sample", "audio_sample_batch", "input_poll", "input_state"), cbs):
        getattr(core, "retro_set_" + n)(cb)
    core.retro_init(); rom = open(job["rom"], "rb").read(); buf = C.create_string_buffer(rom, len(rom))
    core.retro_load_game.restype = C.c_bool
    if not core.retro_load_game(C.byref(R.Game(job["rom"].encode(), C.cast(buf, C.c_void_p), len(rom), None))): sys.exit("core refused the ROM")
    core.retro_get_memory_data.restype = C.c_void_p; core.retro_get_memory_size.restype = C.c_size_t
    size = {i: core.retro_get_memory_size(i) for i in (0, 2, 3)}; ptr = {i: core.retro_get_memory_data(i) for i in (0, 2, 3)}
    kind, _, seed = job["power"].partition(":")
    if kind != "default":
        rnd = random.Random(int(seed or 1))
        for i in (0, 2, 3):
            if size[i] and ptr[i]:
                C.memmove(ptr[i], rnd.randbytes(size[i]) if kind == "random" else bytes([255 if kind == "ones" else 0]) * size[i], size[i])
    if job.get("sram") and size[0]:
        s = open(job["sram"], "rb").read()[:size[0]]; C.memmove(ptr[0], s, len(s))
    snes9x = bool(size[2]); vals = {k: [] for k in job["vars"]}; vram, spr, crash = {}, {}, None
    hdr = 0x7FC0 if len(rom) < 0x10000 or rom[0x7FD5] & 0x2F == 0x20 else 0xFFC0
    brk = struct.unpack_from("<H", rom, hdr + 0x26)[0]
    brk_is_rti = brk >= 0x8000 and rom[(brk - 0x8000 if hdr == 0x7FC0 else brk)] == 0x40
    for f in range(job["frames"]):
        st["f"], st["img"] = f, None; core.retro_run(); marks.append(len(pcm))
        if snes9x:
            for k, (off, typ) in job["vars"].items(): vals[k].append(struct.unpack(FMT[typ], C.string_at(ptr[2] + off, struct.calcsize(FMT[typ])))[0])
            if f in job["vram"]: vram[f] = C.string_at(ptr[3], 65536).hex()
            if f >= 20 and (f % 5 == 0 or f == job["frames"] - 1 or f in job["spr"]):
                s = R.state(core)
                if "REG" in s:
                    c = R.cpu(s); pb, pc = c["PB"], c["PC"]; why = None
                    if pb in (0x7E, 0x7F) or pb & 0x7F < 0x40 and pc < 0x8000: why = "is running outside ROM"
                    elif not brk_is_rti and brk >= 0x8000 and pb & 0x7F == 0 and 0 <= pc - brk < 0x40: why = "is in the BRK handler"
                    elif c["P"] & 0x100: why = "is still in emulation mode"
                    elif not 0x100 <= c["S"] <= 0x1FFF: why = f"has a bad stack pointer ${c['S']:04X}"
                    if why and not crash: crash = f"CPU {why} at frame {f} (${pb:02X}:{pc:04X})"
                    if f in job["spr"]:
                        o = R.oam_of(s["PPU"]); spr[f] = sum(o[i * 4 + 1] < 224 and o[i * 4] - 256 * (o[512 + i // 4] >> i % 4 * 2 & 1) > -16 for i in range(128))
        if f in need and st["img"]:
            w, h, pitch, d = st["img"]; o = bytearray()
            for y in range(h):
                if st["fmt"] == 1:
                    r = d[y * pitch:y * pitch + w * 4]; l = bytearray(w * 3); l[0::3], l[1::3], l[2::3] = r[2::4], r[1::4], r[0::4]; o += l
                else:
                    for v in struct.unpack_from(f"<{w}H", d, y * pitch):
                        o += bytes(((v >> 11) << 3, (v >> 5 & 63) << 2, (v & 31) << 3) if st["fmt"] == 2 else ((v >> 10 & 31) << 3, (v >> 5 & 31) << 3, (v & 31) << 3))
            if w == 512:                       # hi-res: mix each pair, so a missing main or sub screen changes the picture
                for k in range(3): o[k:len(o) // 2:3] = bytes(x + y >> 1 for x, y in zip(o[k::6], o[k + 3::6]))
                o = o[:len(o) // 2]; w = 256; hires.append(f)
            if h in (448, 478): o = b"".join(bytes(o[y * w * 3:(y + 1) * w * 3]) for y in range(0, h, 2)); h //= 2
            if h == 239: o = o[7 * w * 3:(7 + 224) * w * 3]; h = 224
            pic[f] = (w, h, bytes(o).hex())
    pk, a = [], 0
    for m in marks: pk.append(max(map(abs, pcm[a:m]), default=0)); a = m
    sys.stdout.write("\n@@" + json.dumps(dict(pic=pic, vals=vals, vram=vram, spr=spr, crash=crash, peak=pk, snes9x=snes9x, hires=hires)))
    sys.stdout.flush(); os._exit(0)

def run(job):
    p = subprocess.run([sys.executable, os.path.abspath(__file__), "--worker"], input=json.dumps(job), capture_output=True, text=True, timeout=job["frames"] * 0.5 + 60)
    if "\n@@" not in p.stdout: raise RuntimeError(f"emulator run failed: {(p.stderr or p.stdout)[-300:].strip()}")
    r = json.loads(p.stdout.split("\n@@")[1]); r["pic"] = {int(k): (w, h, bytes.fromhex(x)) for k, (w, h, x) in r["pic"].items()}
    r["vram"] = {int(k): bytes.fromhex(x) for k, x in r["vram"].items()}; r["spr"] = {int(k): v for k, v in r["spr"].items()}
    return r

# ---------------------------------------------------------------- test logic
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("tests"); ap.add_argument("--core", required=True); ap.add_argument("--core2"); ap.add_argument("--against")
    ap.add_argument("--power-on", default="default", help="default, zero, ones, random:SEED, or all"); ap.add_argument("--only")
    ap.add_argument("--out"); ap.add_argument("--update-golden", action="store_true"); a = ap.parse_args()
    base = os.path.dirname(os.path.abspath(a.tests)); P = lambda p: os.path.join(base, p)
    try: spec = json.load(open(a.tests, encoding="utf-8"))
    except (OSError, ValueError) as e: print("ERROR", e); sys.exit(2)
    rom = P(spec["rom"])
    if not os.path.exists(rom): print("ERROR no ROM at", rom, "- did the build fail?"); sys.exit(2)
    newer = [f for d, _, fs in os.walk(base) if "test_out" not in d for f in fs if f.endswith((".c", ".h", ".asm", ".inc", ".s")) and f != "hdr.asm" and os.path.getmtime(os.path.join(d, f)) > os.path.getmtime(rom) + 1]
    if newer: print("WARNING the ROM is older than", ", ".join(newer[:4]), "- rebuild before trusting these results")
    print(f"ROM {spec['rom']} {os.path.getsize(rom)} bytes, crc32 {zlib.crc32(open(rom, 'rb').read()):08X}")
    syms = load_syms(P(spec["sym"])) if spec.get("sym") else {}
    out = a.out or P("test_out"); os.makedirs(out, exist_ok=True)
    powers = ["default", "zero", "ones", "random:1", "random:2"] if a.power_on == "all" else [a.power_on]
    fails = total = 0
    for t in spec["tests"]:
        if a.only and a.only not in t["name"]: continue
        n = t["frames"]; shots = t.get("shots", [n - 1]); var, pics, vr, sp, errs = {}, set(shots), set(), set(), []
        for e in t.get("checks", []):
            try:
                for f, g in calls(e):
                    if f == "v": var[f"{g[0]}|{(g + ['u16'])[2]}"] = None; fr = [g[1]]
                    elif f in ("max_of", "min_of"): var[f"{g[0]}|{(g + ['u16'])[3]}"] = None; fr = g[1:3]
                    elif f in ("colors", "pixel", "golden"): pics.add(g[0]); fr = [g[0]]
                    elif f == "diff": pics.update(g[:2]); fr = g[:2]
                    elif f == "text": vr.add(g[0]); fr = [g[0]]
                    elif f == "sprites": sp.add(g[0]); fr = [g[0]]
                    elif f == "peak": fr = g[:2]
                    else: raise ValueError(f"unknown function {f}()")
                    if max(fr) >= n or min(fr) < 0: raise ValueError(f"frame {max(fr)} is not below frames={n}")
                for k in var:
                    if var[k] is None: nm, ty = k.split("|"); var[k] = (address(nm, ty, syms), ty)
            except (ValueError, SyntaxError, KeyError, IndexError) as x: errs.append(f"{e}: {x}")
        if errs: print("ERROR", t["name"]); [print("   ", x) for x in errs]; sys.exit(2)
        job = dict(core=os.path.abspath(a.core), rom=rom, frames=n, press=t.get("press", []), pics=sorted(pics), vars=var, vram=sorted(vr), spr=sorted(sp), sram=P(t["sram"]) if t.get("sram") else None)
        first = None
        for pw in powers:
            total += 1; r = run(dict(job, power=pw)); bad, seen = [], []
            def series(nm, ty): return r["vals"][f"{nm}|{ty}"]
            def text(f, mp, first=0):
                w = struct.unpack_from("<1024H", r["vram"][f] * 2, mp * 2); c = [(x & 1023) - first + 32 for x in w]
                return "\n".join("".join(chr(x) if 32 <= x < 127 else "?" for x in c[y * 32:y * 32 + 32]).rstrip() for y in range(28)).strip("\n")
            def golden(f, file):
                if a.update_golden and pw == powers[0]: R.png(P(file), *r["pic"][f]); print("    saved", file)
                if not os.path.exists(P(file)): raise ValueError(f"{file} does not exist: run --update-golden, then look at it")
                return npix(r["pic"][f], read_png(P(file)))
            fn = dict(v=lambda nm, f, ty="u16": series(nm, ty)[f], max_of=lambda nm, x, y, ty="u16": max(series(nm, ty)[x:y + 1]),
                      min_of=lambda nm, x, y, ty="u16": min(series(nm, ty)[x:y + 1]), text=text, golden=golden, sprites=lambda f: r["spr"][f],
                      colors=lambda f: len({r["pic"][f][2][i:i + 3] for i in range(0, len(r["pic"][f][2]), 3)}),
                      pixel=lambda f, x, y: r["pic"][f][2][(y * r["pic"][f][0] + x) * 3:][:3].hex().upper(),
                      diff=lambda x, y: npix(r["pic"][x], r["pic"][y]), peak=lambda x, y: max(r["peak"][x:y + 1]))
            if not r["snes9x"] and (var or vr or sp): print("ERROR this core gives no memory access; use the snes9x core for --core"); sys.exit(2)
            if r["crash"]: bad.append(r["crash"])
            for e in t.get("checks", []):
                log = []
                try: ok = evaluate(ast.parse(e, mode="eval"), fn, log)
                except (ValueError, KeyError) as x: ok = False; log.append(str(x))
                if not ok: bad.append(e + "\n          " + "; ".join(log))
            if first is None: first = r
            else:
                for f in shots:
                    d = npix(first["pic"][f], r["pic"][f]) if f in first["pic"] and f in r["pic"] else 1
                    if d: bad.append(f"frame {f} differs by {d} pixels from power-on '{powers[0]}': something is used before it is initialised")
            tag = t["name"] + (f" [{pw}]" if len(powers) > 1 else "")
            print(("FAIL " if bad else "PASS ") + tag); [print("     -", b) for b in bad]; fails += bool(bad)
            file = os.path.join(out, re.sub(r"[^\w-]+", "_", tag) + ".png"); got = [(f, r["pic"][f]) for f in shots if f in r["pic"]]
            if got and (bad or pw == powers[0]): sheet(file, got); print("     picture:", os.path.relpath(file), "frames", *[f for f, _ in got])
        if a.against:
            o = run(dict(job, rom=os.path.abspath(a.against), vars={}, power="default"))
            print("     against", a.against + ":", ", ".join(f"frame {f}: {npix(first['pic'][f], o['pic'][f])} px" for f in shots if f in first["pic"] and f in o["pic"]))
        if a.core2:
            near = sorted({x for f in shots for x in range(max(0, f - 12), f + 13)})
            o = run(dict(job, core=os.path.abspath(a.core2), frames=n + 13, pics=near, vars={}, vram=[], spr=[], power="default"))
            res = [(f, min((npix_mapped(first["pic"][f], o["pic"][x], 64 if f in first["hires"] else 0) for x in range(f - 12, f + 13) if x in o["pic"]), default=-1)) for f in shots if f in first["pic"]]
            print("     second emulator:", ", ".join(f"frame {f}: {d} px" for f, d in res) + ("  <- LOOK at both pictures" if any(d > 600 or d < 0 for _, d in res) else ""))
            g2 = [(f, o["pic"][f]) for f in shots if f in o["pic"]]
            if g2: sheet(os.path.join(out, re.sub(r"[^\w-]+", "_", t["name"]) + "_core2.png"), g2)
    print(f"{total - fails} passed, {fails} failed"); sys.exit(bool(fails) or not total)

if __name__ == "__main__":
    worker() if sys.argv[1:] == ["--worker"] else main()
