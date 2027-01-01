#!/usr/bin/env python3
"""Check the built ROM and run the basic tests in an emulator core, in parallel.

  python3 tests/run.py --core snes9x_libretro.so [--only "part of a name"]
"""
import argparse, json, os, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))


def run(*cmd): return subprocess.run([sys.executable, *cmd], capture_output=True, text=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--core", required=True); ap.add_argument("--only", default=""); a = ap.parse_args()
    spec = json.load(open(f"{HERE}/tests.json", encoding="utf-8")); rom, sym = (os.path.join(HERE, spec[k]) for k in ("rom", "sym"))
    if not os.path.exists(rom): sys.exit(f"{rom} not found. Build the game first.")
    data = open(rom, "rb").read(); size = 8 << 20
    # An 8 MB ExLoROM image starts from its second half; both halves carry the same header
    if len(data) != size or data[0x7FB0:0x8000] != data[0x407FB0:0x408000] or data[0x7FD5] != 0x20: sys.exit("The ROM is not a valid 8 MB ExLoROM image.")
    if sum(data) & 0xFFFF != int.from_bytes(data[0x7FDE:0x7FE0], "little"): sys.exit("The ROM checksum is wrong.")
    with tempfile.TemporaryDirectory() as tmp:
        open(f"{tmp}/rear.sfc", "wb").write(data[size // 2:]); r = run(f"{HERE}/check_rom.py", f"{tmp}/rear.sfc", "--sym", sym)
        if r.returncode: sys.exit(r.stdout + r.stderr)
        print("ROM header, vectors, checksum: ok", flush=True)
        tests = [t for t in spec["tests"] if a.only in t["name"]]; bad = 0
        if not tests: sys.exit("No test matches that name.")

        def one(job):
            n, t = job; f = f"{tmp}/{n}.json"; json.dump(dict(rom=rom, sym=sym, tests=[t]), open(f, "w"))
            r = run(f"{HERE}/test_rom.py", f, "--core", os.path.abspath(a.core), "--out", f"{HERE}/out"); return t["name"], r.returncode, r.stdout + r.stderr

        with ThreadPoolExecutor(os.cpu_count()) as pool:
            for name, code, log in pool.map(one, enumerate(tests)):
                print("ok  " if code == 0 else "FAIL", name, flush=True)
                if code: bad += 1; print(log)
    print(f"{len(tests) - bad}/{len(tests)} passed"); sys.exit(bad > 0)


if __name__ == "__main__": main()
