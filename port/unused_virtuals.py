#!/usr/bin/env python3
"""Functions that a class should answer with but does not: the code has X::msg_run(), a base of X has a virtual msg_run() with the same arguments, and the table of virtual functions of X
points elsewhere. It happens where a header shows the function only to the file that has it (for the PS2 build). Reads build/port/libgame.a (after port/link.py)."""
import collections
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIB = str(ROOT / "build" / "port" / "libgame.a")
out = lambda *c: subprocess.run(c, capture_output=True, text=True, errors="replace").stdout  # noqa: E731
raw = [x.split() for x in out("nm", "-U", LIB).splitlines()]
defined = sorted({x[2] for x in raw if len(x) == 3 and x[1] in "Tt" and x[2].startswith("__ZN")})
plain = dict(zip(defined, subprocess.run(["c++filt"], input="\n".join(defined), capture_output=True, text=True).stdout.split("\n")))
# what the tables point to
used = set()
for line in out("objdump", "--macho", "--reloc", LIB).splitlines():
    if m := re.search(r"\b(__ZN\S+)$", line):
        if "UNSIGND" in line or "UNSIGNED" in line:
            used.add(m[1])
# the classes: which bases, which virtual functions
text = "\n".join(p.read_text(errors="replace") for d in ("main", "engine") for p in (ROOT / "src" / d).glob("*.h"))
base = {m[1]: m[2] for m in re.finditer(r"(?m)^class (\w+)\s*:\s*public (\w+)", text)}
virtual = collections.defaultdict(set)
for m in re.finditer(r"(?ms)^(?:class|struct) (\w+)[^;{]*\{(.*?)^\};", text):
    virtual[m[1]] |= set(re.findall(r"virtual [^;{(]*?\b(\w+)\s*\(", m[2]))


def answers(cls, name):
    while cls:
        if name in virtual[cls]:
            return True
        cls = base.get(cls)
    return False


bad = []
for r in defined:
    if m := re.match(r"(?:\w+::)?(\w+)::(\w+)\((.*)\)( const)?$", plain[r]):
        if m[1] in base and m[1] != m[2] and answers(base[m[1]], m[2]) and r not in used:
            bad.append(plain[r])
print("\n".join(sorted(bad)) if bad else "every class answers with its own functions")
