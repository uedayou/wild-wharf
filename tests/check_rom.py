#!/usr/bin/env python3
"""Static check of a SNES ROM: size, header, vectors, checksum. Standard library only.

  python3 check_rom.py game.sfc [--sym game.sym]
Exit code 1 if something would stop the ROM from starting.
"""
import argparse, re, struct, sys

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("rom"); ap.add_argument("--sym"); a = ap.parse_args()
    d = open(a.rom, "rb").read(); err, warn = [], []
    if len(d) % 1024 == 512: warn.append("512-byte copier header (.SMC): remove it for flash carts and modern emulators"); d = d[512:]
    if len(d) < 0x8000: sys.exit(f"ERROR ROM is only {len(d)} bytes; at least 32768 are needed")
    if len(d) % 0x8000: err.append(f"size {len(d)} is not a multiple of 32 KB")
    elif len(d) & (len(d) - 1): warn.append(f"size {len(d)} is not a power of two")
    names = {}
    if a.sym:
        for l in open(a.sym, errors="replace"):
            m = re.match(r"([0-9a-fA-F]{2}):([0-9a-fA-F]{4}) (\S+)$", l.strip())
            if m: names.setdefault(int(m[2], 16), m[3])
    def score(o):
        if len(d) < o + 0x40: return -1
        mode, hi = d[o + 0x15], o == 0xFFC0
        c, k = struct.unpack_from("<HH", d, o + 0x1C)
        return (4 if mode & 0x0F == (1 if hi else 0) and mode & 0xE0 == 0x20 else 0) + (2 if c ^ k == 0xFFFF else 0) \
            + sum(32 <= x < 127 for x in d[o:o + 21]) / 21 + (2 if struct.unpack_from("<H", d, o + 0x3C)[0] >= 0x8000 else 0)
    o = max((0x7FC0, 0xFFC0), key=score); hi = o == 0xFFC0
    print(f"{a.rom}: {len(d)} bytes, header at ${o:X} ({'HiROM' if hi else 'LoROM'})")
    title, mode, rs = d[o:o + 21], d[o + 0x15], d[o + 0x17]
    print(f"title {title.decode('ascii', 'replace')!r}  map mode ${mode:02X}  ROM size ${rs:02X}")
    if score(o) < 4: warn.append("header is missing or damaged: emulators must guess the mapping (use .SNESHEADER)")
    if rs and (1024 << rs) < len(d): warn.append(f"ROMSIZE ${rs:02X} means {1 << rs} KB but the file has {len(d) // 1024} KB")
    s = sum(d) & 0xFFFF; c, k = struct.unpack_from("<HH", d, o + 0x1C)
    if not len(d) & (len(d) - 1): print(f"checksum ${k:04X} " + ("ok" if s == k and c ^ k == 0xFFFF else f"WRONG, should be ${s:04X} (most systems still boot)"))
    def vec(name, off, need):
        v = struct.unpack_from("<H", d, o + off)[0]
        t = d[(v if hi else v - 0x8000)] if v >= 0x8000 else None
        print(f"{name:12s} ${v:04X} {names.get(v, '')}" + (f"  first byte ${t:02X}" if t is not None else "  NOT IN ROM"))
        if t is None: (err if need else warn).append(f"{name} vector ${v:04X} does not point into ROM")
        elif t == 0 and need: err.append(f"{name} vector points at $00 (BRK): probably empty space")
        return v
    vec("RESET", 0x3C, True); vec("NMI native", 0x2A, False); vec("IRQ native", 0x2E, False); vec("BRK native", 0x26, False)
    for m in warn: print("WARNING", m)
    for m in err: print("ERROR", m)
    if not err and not warn: print("OK: nothing here stops the ROM from starting")
    sys.exit(bool(err))

if __name__ == "__main__": main()
