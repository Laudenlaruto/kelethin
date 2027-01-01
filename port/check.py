#!/usr/bin/env python3
"""What this machine's compiler says about the game's code in 64 bits.

    port/check.py [--list KIND] [--files] [file ...]      # about ten seconds for all files

Counts the files that compile and groups the places that stop the others. --list prints every place of a kind (part of its text), --files the files that do not
compile, with their first problem. The online service (it needs the original's old C++ library) is counted on its own."""
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from fnmatch import fnmatch
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ROWS = [row.split(None, 1) for row in (ROOT / "config" / "cflags.txt").read_text().splitlines() if row.strip() and row[0] != "#"]
# a pointer cut to 32 bits or made from 32 bits; a wide number cut on its way into a narrow one is reported where the wide one is our ptrint
CUT = ["-Werror=void-pointer-to-int-cast", "-Werror=pointer-to-int-cast", "-Werror=int-to-pointer-cast", "-Werror=int-to-void-pointer-cast", "-Werror=pointer-integer-compare",
       "-Werror=int-conversion", "-Werror=return-type", "-Wshorten-64-to-32"]


def listed(*folders, new=False):
    """the project's files in these folders, `new`: those, too, that git does not know yet. Without git (the build machine has a copy) all that are there"""
    if (ROOT / ".git").exists() and shutil.which("git"):
        return subprocess.run(["git", "ls-files", *(["-co", "--exclude-standard"] if new else []), *folders], cwd=ROOT, capture_output=True, text=True, check=True).stdout.split()
    return sorted(str(p.relative_to(ROOT)) for d in folders for p in (ROOT / d).rglob("*") if p.is_file())


def flags(f):
    out = []
    for pattern, *rest in ROWS:
        if f == pattern or fnmatch(f, pattern):
            t = shlex.split(rest[0]) if rest else []
            for i, x in enumerate(t):
                if x == "-include":
                    out += t[i:i + 2]
                elif x.startswith(("-I", "-D")) and not x.startswith("-Isrc/lib/"):
                    out.append(x)
    return out


def service(f):
    return "libstdc++" in " ".join(r[1] for r in ROWS if len(r) > 1 and fnmatch(f, r[0]))


def one(f):
    c = ["clang++", "-std=gnu++98"] if f.endswith(".cpp") else ["clang", "-std=gnu89"]
    r = subprocess.run([*c, "-DFAYDARK_PC", "-fno-builtin", "-Wno-everything", *CUT, "-ferror-limit=0", "-fsyntax-only", "-fno-color-diagnostics", "-fno-caret-diagnostics", *flags(f),
                        "-I" + os.path.dirname(f), f], cwd=ROOT, capture_output=True, text=True, errors="replace")
    errors = [x for x in r.stderr.splitlines() if re.search(r"error: ", x)]
    errors += [x.replace("warning:", "error:") for x in r.stderr.splitlines() if "shorten-64-to-32" in x and "ptrint" in x]
    return f, errors


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    want = args.pop(0) if "--list" in sys.argv else None
    files = args or [f for f in listed("src/main", "src/engine", "src/runtime")
                     if f.endswith((".cpp", ".c"))]
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        results = dict(pool.map(one, files))
    online = {f for f in files if service(f)}
    for name, group in [("game", [f for f in files if f.startswith("src/main")]), ("engine", [f for f in files if f.startswith("src/engine") and f not in online]),
                        ("runtime", [f for f in files if f.startswith("src/runtime")]), ("online service", sorted(online))]:
        if group:
            print(f"{name}: {sum(not results[f] for f in group)} of {len(group)} files compile")
    places = defaultdict(set)
    for f, errors in results.items():
        if f not in online:
            for x in errors:
                if m := re.match(r"(.*?):(\d+):\d+: (?:fatal )?error: (.*?)(?: \[.*\])?$", x):
                    places[os.path.normpath(m[1]), int(m[2]), m[3]].add(f)
    kinds, touched = Counter(), defaultdict(set)
    for (_, _, text), users in places.items():
        k = re.sub(r"'[^']*'", "X", text)
        kinds[k] += 1
        touched[k] |= users
    print(f"places without the online service: {len(places)}")
    for k, n in kinds.most_common(30):
        print(f"{n:6} places, {len(touched[k]):4} files: {k[:130]}")
    if want is not None:
        for (f, n, text) in sorted(places):
            if want in text:
                print(f"{f}:{n}: {(ROOT / f).read_text(errors='replace').splitlines()[n - 1].strip()[:150] if (ROOT / f).exists() else ''}")
    if "--files" in sys.argv:
        for f, errors in sorted(results.items()):
            if errors and f not in online:
                print(f"{f}: {errors[0].split('error: ')[-1][:120]}")
    (ROOT / "build").mkdir(exist_ok=True)
    (ROOT / "build" / "portcheck.json").write_text(json.dumps([[f, n, t, sorted(u)] for (f, n, t), u in sorted(places.items())]))


if __name__ == "__main__":
    main()
