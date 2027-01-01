#!/usr/bin/env python3
"""Random formulas arranged by oldfold.py and by the PS2's own compiler on the build server: port/oldfold_test.py HOST DIRECTORY [how many] [random number]"""
import random
import re
import struct
import subprocess
import sys
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import oldfold  # noqa: E402

host, where = sys.argv[1:3]
count = int(sys.argv[3]) if len(sys.argv) > 3 else 400
random.seed(int(sys.argv[4]) if len(sys.argv) > 4 else 1)
real = lambda n: struct.unpack("<f", struct.pack("<I", n))[0]  # noqa: E731


def cut(v):
    n = struct.unpack("<I", struct.pack("<f", float(abs(v))))[0]
    while Fraction(real(n)) > abs(v):
        n -= 1
    return Fraction(real(n)) * (-1 if v < 0 else 1)


CONSTANTS = ["0.1f", "0.3f", "0.7f", "3.0f", "1.3f", "2.0f"]
FACTORS = 5


def make(depth, used):
    """(text, formula)"""
    if depth == 0 or random.random() < 0.15:
        if random.random() < 0.35:
            c = random.choice(CONSTANTS)
            return c, cut(Fraction(c[:-1]))
        v = "abcdef"[len(used) % 6]
        used.append(v)
        return v, v
    kind = random.choice("***++--/")
    a, b = make(depth - 1, used), make(depth - 1, used)
    if kind == "/" and b[1] == 0:
        kind = "+"
    return f"({a[0]} {kind} {b[0]})", oldfold.fold(kind, a[1], b[1], cut)


def factors(x):
    return factors(x[1]) + factors(x[2]) if oldfold.is_op(x, "*") else 1


def big(x):
    return isinstance(x, tuple) and (factors(x) > FACTORS or any(big(y) for y in x[1:] if y is not None))


def show(x):
    """a form that does not depend on what stands left or right in a sum or product"""
    if isinstance(x, Fraction):
        return "%08x" % struct.unpack("<I", struct.pack("<f", float(x)))[0]
    if not isinstance(x, tuple):
        return x
    if x[0] == "neg":
        return "-" + show(x[1])
    if x[0] == "2":
        x = ("+", x[1], x[1])
    a, b = x[1], x[2]
    op = x[0]
    if op == "-" and isinstance(b, Fraction):
        op, b = "+", -b
    if op == "+" and isinstance(a, tuple) and a[0] == "neg":
        op, a, b = "-", b, a[1]
    a, b = show(a), show(b)
    if op in "+*" and a > b:
        a, b = b, a
    return f"({a}{op}{b})"


asked = []
while len(asked) < count:
    used = []
    text, tree = make(random.choice([2, 3, 3, 4]), used)
    if 1 < len(used) <= 6 and len(set(used)) == len(used) and not big(tree) and "0.0" not in text:
        asked.append((text, tree))
source = "".join(f"float p{i}(float a,float b,float c,float d,float e,float f){{return {t};}}\n" for i, (t, _) in enumerate(asked))
r = subprocess.run(["ssh", host, f'cd ~/{where} && cat > build/ask.cpp && build/sdk5.sh "tools/ee-cc -O2 -G8 -ffast-math -mno-check-zero-division -fno-exceptions -S build/ask.cpp -o build/ask.s" && cat build/ask.s; '
                    "rm -f build/ask.cpp build/ask.s"], input=source, capture_output=True, text=True)
answers = {}
for m in re.finditer(r"(?ms)^p(\d+)__\w+:(.*?)\.end", r.stdout):
    reg = {f"$f{12 + i}": "abcdef"[i] for i in range(6)}
    get = lambda n: reg.get(n, n)  # noqa: E731
    for line in m[2].split("\n"):
        w = re.split(r"[\s,]+", line.strip())
        if w[0] == "li.s":
            reg[w[1]] = cut(Fraction(w[2])) if abs(Fraction(w[2])) else Fraction(0)
            v = float(w[2])
            reg[w[1]] = Fraction(struct.unpack("<f", struct.pack("<f", v))[0])      # printed with enough digits for exactly this number
        elif w[0] in ("mul.s", "add.s", "sub.s", "div.s"):
            reg[w[1]] = ({"m": "*", "a": "+", "s": "-", "d": "/"}[w[0][0]], get(w[2]), get(w[3]))
        elif w[0] == "neg.s":
            reg[w[1]] = ("neg", get(w[2]))
        elif w[0] == "mov.s":
            reg[w[1]] = get(w[2])
    answers[int(m[1])] = reg.get("$f0")
wrong = 0
for i, (text, tree) in enumerate(asked):
    if i not in answers or show(tree) != show(answers[i] if answers[i] is not None else Fraction(0)):
        wrong += 1
        if wrong <= 25:
            print(f"{text}\n    rules    {show(tree)}\n    compiler {show(answers.get(i, 'nothing'))}")
print(f"{len(asked)} formulas, {len(answers)} answers, {wrong} arranged differently" + (r.stderr[-300:] if not answers else ""))
