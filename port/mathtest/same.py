#!/usr/bin/env python3
"""Do two machines calculate the same, to the last bit?

    port/mathtest/same.py [ROUNDS] > here.txt                 # builds build/port/same/same and runs it; on both machines
    port/mathtest/same.py --compare mac.txt linux.txt         # what differs
    build/port/same/same ROUNDS NAME                          # every result of one function

The random numbers are the same everywhere. It goes through ps2_fdiv and ps2_sqrtf, what processors do in their own way (conversions, divisions by 0, shifts, comparisons...), the game's C
library and its own mathematics, and the engine's if port/build.sh has written its list (build/port/calls.inc; to another machine it has to be copied)."""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "port"))
import cc  # noqa: E402
import check  # noqa: E402
import link  # noqa: E402

OUT = ROOT / "build" / "port" / "same"
GAME = ["evalhermite3d", "matpostrot33", "matpostrot34", "matrot33", "matrot34", "matrot44", "matinvert44", "hermitespline", "animationstate", "contactforces", "boundingsphere", "body", "particledef",
        "segmentlinehit", "stubs9", "stubs18", "colorscaleby", "vblankhandler", "menurun"]
ENGINE = re.compile(r"(vimatrix[0-9a-z_]*|viquat[0-9a-z_]*|vivect[0-9][0-9a-z_]*|vibbox[0-9a-z_]*|viplane[0-9a-z_]*)\.cpp")
LINE = re.compile(r"(.{70}) (\S+) +in (\w+) out (\w+) (\w+) none (\d+)")


def compare(a, b):
    a, b = ({(m[1].strip(), m[2]): m.groups()[2:] for m in map(LINE.match, Path(f).read_text().splitlines()) if m} for f in (a, b))
    if missing := a.keys() ^ b.keys():
        print("only in one of them:", *sorted(missing))
    both = [k for k in a if k in b]
    names = lambda c: ", ".join(f"{n} ({w})" for n, w in c) or "none"  # noqa: E731
    wrong = [k for k in both if a[k][0] != b[k][0]]
    sign = [k for k in both if k not in wrong and a[k][1] != b[k][1] and a[k][2] == b[k][2]]
    other = [k for k in both if k not in wrong and a[k][2] != b[k][2]]
    print(f"{len(both)} lines; the same to the last bit: {len(both) - len(wrong) - len(sign) - len(other)}")
    print(f"other numbers went in: {names(wrong)}\nthe same but for the sign and contents of what is no number, or for what is too near to zero to count: {names(sign)}\nother results: {names(other)}")
    return bool(missing or wrong or other)


def main():
    if sys.argv[1:2] == ["--compare"]:
        sys.exit(compare(*sys.argv[2:4]))
    OUT.mkdir(parents=True, exist_ok=True)
    mac = sys.platform == "darwin"
    for n in ("calls.inc", "decl.inc"):
        if (OUT.parent / n).exists():
            text = (OUT.parent / n).read_text()
            (OUT / n).write_text(text if mac else text.replace('asm("_', 'asm("'))
    math, renamed = link.math_library()
    plain = [x for x in renamed if re.fullmatch(r"-D(acos|asin|atan2|atan|sin|cos|tan|floor|ceil|fmod|exp|pow|sqrt|log|log10)f?=.*", x)]
    files = [f"src/main/{n}.cpp" for n in GAME] + sorted(f"src/engine/{p.name}" for p in (ROOT / "src/engine").glob("*.cpp") if ENGINE.fullmatch(p.name)) + ["port/engine/vu0.cpp", "port/mathtest/same_game.cpp"]
    parts = ["-ffunction-sections", "-fdata-sections"]
    jobs = [(f, ["clang", *link.MATH, f"-I{os.path.dirname(os.path.dirname(f))}/common", *renamed]) for f in math]
    jobs += [(f, ["clang++", "-std=gnu++98", *link.GAME, *([] if mac else parts), *plain, *check.flags(f), "-I" + os.path.dirname(f), "-Isrc/engine", "-Isrc/main", "-I."]) for f in files]
    jobs += [("port/mathtest/same.cpp", ["clang++", "-std=c++20", "-O1", "-ffp-contract=off", "-fno-builtin", "-DFAYDARK_PC", "-w", "-I.", f"-I{OUT}", "-Isrc/engine"])]
    jobs += [(f, ["clang++", "-std=c++20", "-O2", "-fwrapv", "-w", "-I.", *([] if mac else parts)]) for f in ("port/platform/numbers.cpp", "port/platform/platform.cpp")]

    def one(job):
        f, command = job
        o = OUT / (f.replace("/", "__") + ".o")
        newest = max(os.stat(x).st_mtime for x in (ROOT / f, cc.__file__, __file__, ROOT / "port/mathtest/same.h"))
        if not o.exists() or o.stat().st_mtime < newest:
            command = [*command, "-c", f, "-o", str(o)]
            code, messages = cc.compile(command, ROOT) if f.startswith("src/") or "game" in f or "vu0" in f else (lambda r: (r.returncode, r.stderr))(subprocess.run(command, cwd=ROOT, capture_output=True, text=True))
            if code:
                sys.stderr.write(f"{f}: {messages[:1500]}\n")
                return None
        return str(o)
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        objects = list(pool.map(one, jobs))
    if None in objects:
        sys.exit(1)
    # the rest of these files needs all of the game; none of that is called
    rest = ["-Wl,-dead_strip", "-Wl,-undefined,dynamic_lookup"] if mac else ["-pie", "-Wl,--gc-sections", "-Wl,-z,muldefs", "-Wl,--no-demangle"]
    r = subprocess.run(["clang++", *objects, *rest, "-o", str(OUT / "same")], capture_output=True, text=True)
    if r.returncode and (missing := set(re.findall(r"undefined references? to `([^']+)'", r.stderr))):
        (OUT / "missing").write_text("\n".join(f"-Wl,--defsym={n}=0" for n in sorted(missing)))
        r = subprocess.run(["clang++", *objects, *rest, f"@{OUT / 'missing'}", "-o", str(OUT / "same")], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stderr[-3000:])
    sys.exit(subprocess.run([str(OUT / "same"), *(sys.argv[1:] or ["1000"])]).returncode)


if __name__ == "__main__":
    main()
