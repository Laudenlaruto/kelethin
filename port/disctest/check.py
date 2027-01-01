#!/usr/bin/env python3
"""Compare what the game's file functions read from the disc (build/port/disctest) with a reading of the image that shares no code with them.

    port/disctest/check.py IMAGE        # every file, its contents, and the parts of every .LMP; about half a minute"""
import os
import struct
import subprocess
import sys
import zlib
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
S = 2048


def directory(f, start, sector, size):
    f.seek((start + sector) * S)
    d = f.read((size + S - 1) // S * S)
    i = 0
    while i < len(d):
        if not d[i]:
            i = (i // S + 1) * S
            continue
        at, length = struct.unpack_from("<I4xI", d, i + 2)
        name = d[i + 33:i + 33 + d[i + 32]]
        if name not in (b"\0", b"\1"):
            yield name.decode("latin1").split(";")[0], start + at, length, bool(d[i + 25] & 2)
        i += d[i]


def layer(f, start):
    f.seek((start + 16) * S)
    v = f.read(S)
    assert v[1:6] == b"CD001"
    where = struct.unpack_from("<I4xI", v, 158)
    for part in ("BG", "DATA"):
        where = next((a - start, n) for name, a, n, d in directory(f, start, *where) if d and name == part)
    return [x for x in directory(f, start, *where) if not x[3]], struct.unpack_from("<I", v, 80)[0]


def one(job):
    image, name, at, size = job
    with open(image, "rb") as f:
        f.seek(at * S)
        total, left, first = 0, size, b""
        while left:
            b = f.read(min(left, 1 << 24))
            if not b:
                break
            if not first:
                first = b
            total, left = zlib.crc32(b, total), left - len(b)
    out = [f"file {name} {size} {total:08x}"]
    if name.endswith(".LMP") and size < 100 << 20:
        count = struct.unpack_from("<H", first)[0] if len(first) >= 4 else 0
        for i in range(count):
            n, offset, length = struct.unpack_from("<III", first, 4 + 12 * i)
            out.append(f"part {name} {i} {first[n:first.index(0, n)].decode('latin1')} {offset} {length}")
    return out


def main():
    image = sys.argv[1]
    with open(image, "rb") as f:
        files0, length = layer(f, 0)
        files1, _ = layer(f, length - 16)
    # the game looks on the layer it used last, so a file on both layers may come from either: they have to be equal
    places = {}
    for name, at, size, _ in files0 + files1:
        places.setdefault(name, []).append((at, size))
    jobs = [(image, n, *p) for n, v in places.items() for p in v]
    n = 8
    with ProcessPoolExecutor() as pool, ThreadPoolExecutor(n) as runs:
        game = [runs.submit(lambda k=k: subprocess.run([str(ROOT / "build/port/disctest"), image, str(k), str(n)], capture_output=True, text=True, errors="replace")) for k in range(n)]
        mine = {}
        for job, out in zip(jobs, pool.map(one, jobs, chunksize=4)):
            mine.setdefault(job[1], []).append(out)
        game = [g.result() for g in game]
    lines = [x for g in game for x in g.stdout.splitlines()]
    bad = [f"the game stopped: {g.stderr[-300:]}" for g in game if g.returncode]
    twice = [k for k, v in mine.items() if any(x != v[0] for x in v)]
    names = [x.split(" ", 2)[1:] for x in lines if x.startswith("name ")]
    if sorted(names) != sorted([["0", x[0]] for x in files0] + [["1", x[0]] for x in files1]):
        bad.append(f"the directories differ: {len(names)} names in the game, {len(files0) + len(files1)} here")
    theirs = {}
    for x in lines:
        if x.startswith(("file ", "part ")):
            f = x.split(" ")[1]
            if x.startswith("file "):
                theirs.setdefault(f, []).append([])
            theirs[f][-1].append(x)
    parts = 0
    for name, runs_ in theirs.items():
        for r in runs_:
            parts += len(r) - 1
            if r not in mine.get(name, []):
                w = mine.get(name, [[]])[0]
                k = next((i for i in range(max(len(r), len(w))) if i >= len(r) or i >= len(w) or r[i] != w[i]), 0)
                bad.append(f"{name}: the game has '{r[k] if k < len(r) else 'nothing'}', the disc '{w[k] if k < len(w) else 'nothing'}'")
    missing = set(mine) - set(theirs)
    print(f"{len(files0)} and {len(files1)} files on the layers, {len(mine)} names ({len(twice)} not the same on both), {sum(p[1] for v in places.values() for p in v) >> 20} MB; "
          f"read by the game: {len(theirs)} names, {parts} parts of .LMP files")
    print("memory:", *[x for x in lines if x.startswith(("memory", "heap"))][:1], "| heap after reading:", *sorted({x for x in lines if x.startswith("heap")}))
    print(f"different: {len(bad)}, not read: {len(missing)}")
    for b in bad[:12]:
        print("  ", b)
    return bool(bad or missing)


if __name__ == "__main__":
    os.chdir(ROOT)
    sys.exit(main())
