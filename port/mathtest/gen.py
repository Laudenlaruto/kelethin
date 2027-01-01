#!/usr/bin/env python3
"""Writes the calls of the math test: one for every function of the engine's math files, from config/decompiled.txt and build/symbol_map.json."""
import json
import re
import subprocess
import sys
from pathlib import Path

FAYDARK = Path(sys.argv[1])
FILES = re.compile(r"src/engine/(vimatrix\w*|viquat\w*|vivect\d\w*|vibbox\w*|viplane\w*)\.cpp$")
smap = json.loads((FAYDARK / "build" / "symbol_map.json").read_text())
info = {f["name"]: f for u in smap["files"] for f in u["functions"]}
out, n = [], 0
objects = [str(x) for x in Path(sys.argv[2]).glob("m_*.o")]
plain_names = subprocess.run(["nm", "-gU", *objects], capture_output=True, text=True).stdout.split("\n")
real = [x.split()[-1] for x in plain_names if " T " in x]
shown = subprocess.run(["c++filt"], input="\n".join(real), capture_output=True, text=True).stdout.split("\n")
symbols = dict(zip(shown, real))
for line in (FAYDARK / "config" / "decompiled.txt").read_text(errors="replace").splitlines():
    p = line.split()
    if len(p) < 2 or line.startswith("#") or not FILES.match(p[1]):
        continue
    f = info[p[0]]
    m = re.match(r"(?:(\w+)::)?(operator(?:\(\)|[^(\s]+)|~?\w+)\((.*)\)( const)?$", f["pretty"])
    cls, name, args, const = m[1], m[2], m[3].strip(), bool(m[4])
    kinds, call, ptr, fl, it, db = [], [], 0, 0, 0, 0
    if cls:
        kinds.append(cls); this = f"((%s{cls} *)a.p[0])" % ("const " if const else ""); ptr = 1
    for a in filter(None, (x.strip() for x in args.split(","))):
        if a.endswith(("&", "*")):
            t = a[:-1].replace("const", "").strip()
            c = "const " if "const" in a else ""
            call.append(("*" if a.endswith("&") else "") + f"({c}{t} *)a.p[{ptr}]")
            kinds.append(t + ("*" if t in ("float", "double") else "")); ptr += 1
        elif a == "float":
            call.append(f"a.f[{fl}]"); fl += 1; kinds.append("float")
        elif a == "double":
            call.append(f"a.d[{db}]"); db += 1; kinds.append("double")
        elif a == "int":
            call.append(f"a.i[{it}]"); it += 1; kinds.append("int")
        else:
            sys.exit(f"{f['pretty']}: {a}")
    args = ", ".join(call)
    if name == cls:
        e = f"(void)new (a.p[0]) {cls}({args})"
    elif name.startswith("~"):
        e = f"{this}->{name}()"
    elif cls:
        e = f"{this}->{name}({args})"
    else:
        e = f"{name}({args})"
    source = Path(p[1]).read_text()
    if cls and re.search(rf"(?m)^(class|struct) {cls} (:[^{{]*)?\{{", source):
        # the class is written out in that file only, and vimath.h's lacks the function: call it by its symbol
        returns = re.search(rf"(?m)^(\w+) &?{cls}::{re.escape(name)}\(", source)[1]
        plain = f["pretty"].replace(" &", "&").replace(" *", "*")
        params = [f"{'const ' if const else ''}{cls} *"] + [x.strip() for x in m[3].split(",") if x.strip()]
        out.insert(0, f"{returns} call_{n}({', '.join(params)}) asm(\"{symbols[plain]}\");")
        e = f"call_{n}({this}{', ' if args else ''}{args})"
        n += 1
    if name == "operator=":
        e = f"(void)({e})"
    at = f["addr"] if isinstance(f["addr"], int) else int(f["addr"], 16)
    out.append(f'    {{ "{f["pretty"]}", 0x{at:08X}, "{" ".join(kinds)}", {int(name.startswith("~"))}, KIND({e}), [](Args &a) {{ KEEP({e}); }} }},')
print("// Written by port/mathtest/gen.py")
decl = [x for x in out if " asm(" in x]
Path(sys.argv[3]).write_text("\n".join(decl) + "\n")
print("\n".join(x for x in out if " asm(" not in x))
