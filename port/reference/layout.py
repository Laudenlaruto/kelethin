#!/usr/bin/env python3
"""Where the members of the game's classes lie, on the PS2 and here: build/port/layout.txt, for the comparison of whole objects (reference/fields.cpp).

clang lays every class out twice: for this machine, and for 32-bit Windows, which has addresses of 4 bytes and, like the old compiler, puts nothing into the
gap at the end of a base class. The second is the PS2's layout but for the table of virtual functions: the old compiler puts its address behind the members of the first class that has
virtual functions, clang in front of them.

A line for a class: "class NAME SIZE_PS2 SIZE_HERE", then its members: "PS2 HERE SIZE KIND NAME", KIND n (a number), b (a truth value) or p (an address)."""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "port"))
import check  # noqa: E402

PLAIN = {"char": 1, "signed char": 1, "unsigned char": 1, "bool": 1, "_Bool": 1, "short": 2, "unsigned short": 2, "int": 4, "unsigned int": 4, "float": 4, "long": 8, "unsigned long": 8, "long long": 8,
         "unsigned long long": 8, "double": 8}
LONG = re.compile(r"(?<!long )\b(unsigned )?long\b(?! long)(?! double)")


def dump(file: str, ps2: bool) -> dict:
    """the classes that `file` sees: name -> (size, [(offset, depth, type, member)])"""
    common = ["-std=gnu++98", "-w", "-fno-builtin", *check.flags(file), "-I" + os.path.dirname(file)]
    target = ["--target=i686-pc-windows-msvc", "-nostdinc"] if ps2 else ["-DFAYDARK_PC"]
    p = subprocess.run(["clang++", *common, *target, "-E", file], cwd=ROOT, capture_output=True, text=True, errors="surrogateescape")
    if p.returncode:
        return {}
    text = p.stdout
    if ps2:
        text = LONG.sub(lambda m: (m[1] or "") + "long long", text)
        text = re.sub(r"\bbool\b", "int", text)                 # four bytes in the old compiler
    r = subprocess.run(["clang++", *[c for c in common if not c.startswith("-I")], *target, "-x", "c++-cpp-output", "-fsyntax-only", "-ferror-limit=0", "-Xclang", "-fdump-record-layouts-complete", "-"], cwd=ROOT,
                       input=text, capture_output=True, text=True, errors="surrogateescape")
    out = {}
    for block in r.stdout.split("*** Dumping AST Record Layout\n")[1:]:
        rows, size = [], 0
        for line in block.split("\n"):
            if m := re.match(r"\s*(\d+)(:[\d-]+)? \|(\s+)(.*)$", line):
                rows.append((int(m[1]), (len(m[3]) - 1) // 2, m[4], bool(m[2])))
            elif m := re.search(r"\[sizeof=(\d+)", line):
                size = int(m[1])
        if rows and "(anonymous" not in rows[0][2] and "(unnamed" not in rows[0][2]:
            out[re.sub(r"^(class|struct|union) ", "", rows[0][2]).replace(" (empty)", "")] = (size, rows)
    return out


def leaves(name: str, classes: dict, at=0, prefix="", depth=0):
    """the members down to numbers and addresses: (path, offset, kind, size)"""
    size, rows = classes[name]
    path, below, around = [], None, {0: name}                      # around: the class at each level
    for i, (offset, level, text, bits) in enumerate(rows[1:], 1):
        if below is not None and level > below:
            continue                                # inside of a FilePointer
        below = None
        del path[level - 1:]
        text = re.sub(r" \((primary )?(virtual )?base\)( \(empty\))?$| \(empty\)$", "", text)
        if "table pointer" in text:
            path.append("")
            yield prefix + "(table)", at + offset, "t", 0
            continue
        inner = i + 1 < len(rows) and rows[i + 1][1] > level
        if re.match(r"(class |struct )?(FilePointer<|PlayerObject\b)", text):
            inner, below = False, level
        base = re.fullmatch(r"(class|struct) [\w:<>, ]+", rows[i][2].split(" (")[0]) and "(" in rows[i][2] and "base)" in rows[i][2]
        m = re.match(r"(.*?)\s?([A-Za-z_]\w*)$", text)
        member = "" if base else m[2] if m else "?"
        kind = text if base else m[1].strip() if m else text
        path.append("" if base else member + ".")
        full = prefix + "".join(path)
        around[level] = re.sub(r"^(class|struct|union) ", "", kind).strip()
        if inner or base:
            continue
        full = full.rstrip(".")
        dims = [int(d) for d in re.findall(r"\[(\d+)\]", kind)]
        kind = re.sub(r"\s*(\[\d+\])+$", "", kind)
        count = 1
        for d in dims:
            count *= d
        kind = re.sub(r"^(class|struct|union|enum|volatile|const) ", "", kind)
        scope = around.get(level - 1, "")               # a class inside of the class or of its namespace: its name stands there without the outer one
        while scope and f"{scope}::{kind}" not in classes:
            scope = scope.rpartition("::")[0]
        if scope:
            kind = f"{scope}::{kind}"
        if kind.startswith("FilePointer<") or kind == "PlayerObject":
            element = ("p", 4)
        elif "*" in kind or "&" in kind:
            element = ("p", 0)
        elif kind in PLAIN:
            element = ("n", PLAIN[kind])
        elif kind in classes and depth < 8:
            one = classes[kind][0]
            for k in range(count):
                yield from leaves(kind, classes, at + offset + k * one, f"{full}[{k}]." if dims else full + ".", depth + 1)
            continue
        elif re.fullmatch(r"[\w:]+", kind):
            element = ("n", 4)                      # an enumeration
        else:
            continue
        if bits:
            continue
        if element[0] == "p":
            for k in range(count):
                yield (f"{full}[{k}]" if dims else full), (at + offset, k), "p", element[1]
        else:
            yield full, at + offset, "n", element[1] * count


def numbered(members) -> list:
    """a member may be called like one of its base class: the second of a name gets a mark"""
    seen, out = {}, []
    for path, *rest in members:
        seen[path] = seen.get(path, 0) + 1
        out.append((path if seen[path] == 1 else f"{path}#{seen[path]}", *rest))
    return out


def one(file: str) -> dict:
    ps2, here = dump(file, True), dump(file, False)
    out = {}
    for name in ps2.keys() & here.keys():
        try:
            a, b = numbered(leaves(name, ps2)), numbered(leaves(name, here))
        except RecursionError:
            continue
        table = [at for p, at, k, _ in a if k == "t"]
        # where the first class with virtual functions ends: its members move up by one address on the PS2
        rows, lines = {}, []
        gap = min((p[1][0] + 4 * p[1][1] if p[2] == "p" else p[1] for p in a if p[2] != "t"), default=4) if table and table[0] == 0 else 0
        for p, at, k, s in b:
            if k != "t":
                at = at[0] + at[1] * (s or 8) if k == "p" else at
                rows.setdefault(p, (at, k, s))
        for p, at, k, s in a:
            if k == "t" or p not in rows:
                continue
            at = at[0] + at[1] * 4 if k == "p" else at
            if table and table[0] == 0 and at < first_end(name, ps2):
                at -= gap
            h, k2, s2 = rows[p]
            if k == "n" and s == 4 * s2 and s2 < 64:
                k, s = "b", s2                          # truth values: four bytes each there, one here
                lines.append((at, h, s, k, p))
            elif k == k2 and (k == "p" or s == s2):
                lines.append((at, h, s2 or 8 if k == "p" else s, k, p))
        out[name] = (ps2[name][0], here[name][0], lines)
    return out


def first_end(name: str, classes: dict) -> int:
    """the size of the first class with virtual functions in the line of bases"""
    size, rows = classes[name]
    first = name
    for offset, level, text, _ in rows[1:]:
        m = re.match(r"(?:class|struct) ([\w:]+) \((?:primary )?base\)", text)
        if m and offset == 0 and m[1] in classes and any("table pointer" in r[2] for r in classes[m[1]][1]):
            first = m[1]
        elif "table pointer" not in text:
            break
    return classes[first][0]


def main():
    files = [f for f in check.listed("src/main") if f.endswith(".cpp") and not re.search(r"/(dtorstub|typeinfo)\d", f)]
    # a file is needed when it sees a class that no other has shown yet: the ones that define classes, and one per header
    texts = {f: (ROOT / f).read_text(errors="replace") for f in files}
    chosen, seen = [], set()
    for f in sorted(files, key=lambda f: -texts[f].count("#include")):
        new = set(re.findall(r'(?m)^#include "([\w/.]+)"', texts[f])) - seen
        if new or re.search(r"(?m)^class \w+ : public", texts[f]):
            chosen.append(f)
            seen |= new
    classes = {}
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        for r in pool.map(one, chosen):
            for n, v in r.items():
                if n not in classes or len(v[2]) > len(classes[n][2]):
                    classes[n] = v
    out = ROOT / "build" / "port" / "layout.txt"
    out.write_text("".join(f"class {n} {a} {b}\n" + "".join(f"{p} {h} {s} {k} {m}\n" for p, h, s, k, m in rows) for n, (a, b, rows) in sorted(classes.items()) if " " not in n))
    print(f"{len(chosen)} files, {len(classes)} classes, {sum(len(v[2]) for v in classes.values())} members")


if __name__ == "__main__":
    main()
