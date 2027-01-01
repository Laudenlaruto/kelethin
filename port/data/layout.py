#!/usr/bin/env python3
"""Compare the layouts in tables.inc with those of this machine's compiler (clang): size of every class, and where its pointers are.

    port/data/layout.py        # about half a minute

gen.py takes the layouts from GCC on Linux; this is the check that the Mac agrees. A round trip (test.cpp) cannot notice a difference."""
import os
import re
import subprocess
import sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
want = {}
for m in re.finditer(r"(?m)^TYPE\((\d+), (\w+), (\w+), (.*?)\)   // (.+)$", (ROOT / "port/data/tables.inc").read_text()):
    if not re.search(r"number|ptrint|\*|^bool$|\[|function", m[5]):
        want[m[5]] = int(m[3], 16), sorted(int(r[1], 16) for r in re.finditer(r"RUN\(P, \w+, (\w+),", m[4]))


def dump(f):
    r = subprocess.run(["clang++", "-std=gnu++98", "-DFAYDARK_PC", "-fno-builtin", "-w", "-ferror-limit=0", "-fsyntax-only", "-Xclang", "-fdump-record-layouts-complete", "-I" + str(Path(f).parent), f],
                       cwd=ROOT, capture_output=True, text=True, errors="replace")
    out = {}
    for block in r.stdout.split("*** Dumping AST Record Layout")[1:]:
        lines = [x for x in block.split("\n") if re.match(r"\s*[\d:-]*\s*\|", x)]
        if not lines:
            continue
        name = re.sub(r"^\s*\d+ \| (?:struct|class|union) ", "", lines[0]).strip()
        size = re.search(r"sizeof=(\d+)", block)
        pointers, whole = [], True
        for x in lines[1:]:
            q = re.match(r"\s*(\d+) \|\s+(.*?)(\w*)$", x)
            if not q:
                continue
            t = q[2].strip()
            if "vtable pointer" in x:
                continue
            a = re.search(r"((?:\[\d+\])+)$", t)
            n = 1
            for d in re.findall(r"\[(\d+)\]", a[1]) if a else []:
                n *= int(d)
            base = t[:a.start()].strip() if a else t
            if base.endswith("*") or "(*" in t or base.endswith("&"):
                pointers += [int(q[1]) + 8 * i for i in range(n)]
            elif a and re.match(r"(struct|class|union|\w+::)", base) or a and not re.match(r"(const |volatile |unsigned |signed )*(char|short|int|long|float|double|bool|_Bool)\b", base):
                whole = False                       # an array of classes: its pointers are not in this list
        if name in want and size:
            out[name] = int(size[1]), sorted(set(pointers)), whole
    return out


files = sorted(str(p.relative_to(ROOT)) for d in ("main", "engine") for p in (ROOT / "src" / d).glob("**/*.cpp"))
seen = defaultdict(set)
with ThreadPoolExecutor(os.cpu_count()) as ex:
    for d in ex.map(dump, files):
        for k, (s, p, w) in d.items():
            seen[k].add((s, tuple(p), w))
bad = 0
for k, (s, p) in sorted(want.items()):
    ok = [x for x in seen[k] if x[0] == s and (not x[2] or list(x[1]) == p)]
    if seen[k] and not ok:
        bad += 1
        print(f"{k}: tables.inc has {s:#x} bytes, pointers at {p}; this compiler {[(hex(a), b) for a, b, _ in seen[k]]}")
missing = [k for k in want if not seen[k]]
print(f"classes in tables.inc {len(want)}, compared {len(want) - len(missing)}, different {bad}; not seen by this compiler: {missing}")
sys.exit(bool(bad))
