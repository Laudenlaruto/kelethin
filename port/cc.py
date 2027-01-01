#!/usr/bin/env python3
"""Compile a file of the game with the numbers it had.

    port/cc.py clang++ FLAGS... -c FILE -o OBJECT

The old compiler cut decimal constants off (0.465994f is the next float below it), today's round them: of the constants in src/main where that matters, 324 are in the
original cut off and none rounded. So the preprocessed text gets every decimal constant replaced by one that means the original's value here.

Then the calculations. The PS2 cuts results off, in single precision (the processor) and in double precision (the C library, which does it without the processor's help;
tried with port/ee: of 40,000 results where it matters none is rounded). PS2Numbers in platform/platform.h switches this machine to that. Only divisions and square roots of
single precision are rounded, as PCSX2 has it: they become calls of ps2_fdiv and ps2_sqrtf in platform/numbers.cpp, in the compiler's own intermediate code.

Only the processor rounds, though: what the old compiler could work out itself, 1.0f / 60.0f for one, it cut off, divisions too (116 times 3c888888 in the executable, never 3c888889). Today's
compiler leaves such calculations alone with -frounding-math, and known() does them. It also put the steps of a calculation into another order (oldfold.py)."""
import os
import re
import struct
import subprocess
import sys
from fractions import Fraction
from functools import lru_cache
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import oldfold  # noqa: E402

# texts and characters, or a decimal constant with its f
TOKEN = re.compile(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'|(?<![\w.])((?:\d+\.\d*|\.\d+)(?:[eE][-+]?\d+)?|\d+[eE][-+]?\d+)([fF]?)(?![\w.])')


# The library's functions of single precision write "float L1 = 6.0000002384e-01;". The original has these cut off as well; cut off as a double, today's compiler would round it up again.
SINGLE = re.compile(r"/libm/\w+/[eskw]f_\w+\.c$")

# In LLVM's text (-frounding-math) every calculation is a call that says so, and what is not exact stays there even when all of it is known.
NUMBER = r"(?:[-+]?\d+\.\d+e[-+]\d+|0x[0-9A-F]{1,16}|-?\d+)"
KNOWN = re.compile(r"(?m)^(\s*%\S+ = )(?:tail |notail |musttail )?call (float|double) @llvm\.experimental\.constrained\.(fadd|fsub|fmul|fdiv|fptrunc|sitofp|uitofp)\.[\w.]+\("
                   r"(?:float|double|i\d+) (" + NUMBER + r")(?:, (?:float|double) (" + NUMBER + r"))?, metadata [^)]*\)[^,\n]*")
CALL = r"@llvm\.experimental\.constrained\.%s\.f32\(((?:[^(),]|\([^()]*\))+)%s, metadata [^)]*\)"


def number(text: str, whole: bool) -> Fraction:
    if whole:
        return Fraction(int(text))
    if text.startswith("0x"):
        v = struct.unpack("<d", struct.pack("<Q", int(text, 16)))[0]
        if v != v or abs(v) == float("inf"):
            raise ValueError("not a number")
        return Fraction(v)
    return Fraction(text)


def known(m) -> str:
    """a calculation with known numbers, done as the old compiler did it: cut off, whatever it is"""
    kind, operation = m[2], m[3]
    try:
        a = number(m[4], operation in ("sitofp", "uitofp"))
        b = number(m[5], False) if m[5] else None
    except ValueError:
        return m[0]
    if operation == "fdiv" and not b:
        return m[0]                             # left to the processor
    if kind == "double" and operation in ("fadd", "fsub") and a and b:
        # The PS2 adds doubles with a function of its library, which leaves a number out that is 2^64 times smaller; sqrt() finds out with 1.0 - 1e-300 how this machine rounds.
        if abs(a) >= abs(b) * 2 ** 64:
            b = Fraction(0)
        elif abs(b) >= abs(a) * 2 ** 64:
            a = Fraction(0)
    v = {"fadd": lambda: a + b, "fsub": lambda: a - b, "fmul": lambda: a * b, "fdiv": lambda: a / b}.get(operation, lambda: a)()
    code, bits, most = ("<f", "<I", 0x7F7FFFFF) if kind == "float" else ("<d", "<Q", 0x7FEFFFFFFFFFFFFF)
    value = lambda n: struct.unpack(code, struct.pack(bits, n))[0]  # noqa: E731
    size = abs(v)
    try:
        n = min(struct.unpack(bits, struct.pack(code, float(size)))[0], most)
    except OverflowError:
        n = most
    while n and Fraction(value(n)) > size:
        n -= 1
    if n < (1 << 23 if kind == "float" else 1 << 52):
        n = 0
    result = struct.unpack("<Q", struct.pack("<d", -value(n) if v < 0 else value(n)))[0]
    return f"{m[1]}bitcast {kind} 0x{result:016X} to {kind}"


STEP = re.compile(r"^(\s*)(%\S+) = (?:tail |notail |musttail )?call (float|double) @llvm\.experimental\.constrained\.(fadd|fsub|fmul|fdiv)\.f(?:32|64)\((?:float|double) ([^,]+), (?:float|double) ([^,]+), "
                  r"(metadata [^)]*)\)(.*)$")
NEGATIVE = re.compile(r"^(\s*)(%\S+) = fneg (float|double) ([^,\s]+)(.*)$")
SIGN = {"fadd": "+", "fsub": "-", "fmul": "*", "fdiv": "/"}
NAME = {v: k for k, v in SIGN.items()}


def cutter(kind: str):
    single = kind == "float"
    code, bits, most, least = ("<f", "<I", 0x7F7FFFFF, 1 << 23) if single else ("<d", "<Q", 0x7FEFFFFFFFFFFFFF, 1 << 52)
    value = lambda n: Fraction(struct.unpack(code, struct.pack(bits, n))[0])  # noqa: E731

    def f(v: Fraction) -> Fraction:
        size = abs(v)
        try:
            n = min(struct.unpack(bits, struct.pack(code, float(size)))[0], most)
        except OverflowError:
            n = most
        while n and value(n) > size:
            n -= 1
        r = value(n) if n >= least else Fraction(0)
        return -r if v < 0 else r
    return f


CUT = {"float": cutter("float"), "double": cutter("double")}


def constant(v: Fraction) -> str:
    return "0x%016X" % struct.unpack("<Q", struct.pack("<d", float(v)))[0]


def arranged(ir: str, tell=None) -> str:
    """The calculations of every expression in the order that the old compiler gave them (oldfold.py). `ir` is the code as it was written, before anything is made faster: what one step
    of an expression hands to the next has a name of its own, used once; what goes through a variable is stored and loaded."""
    out = []
    for part in re.split(r"(?m)(^define [^\n]*\{\n.*?^\}\n)", ir, flags=re.S):
        out.append(function(part, tell) if part.startswith("define ") else part)
    return "".join(out)


def function(text: str, tell) -> str:
    lines = text.split("\n")
    uses, steps = {}, {}
    for i, line in enumerate(lines):
        for n in re.findall(r"%[\w.$-]+", line.split(", !dbg")[0]):
            uses[n] = uses.get(n, 0) + 1            # its own line counts, too
        if m := STEP.match(line):
            steps[m[2]] = (i, m[3], SIGN[m[4]], m[5], m[6], m[1], m[7], m[8])
        elif m := NEGATIVE.match(line):
            steps[m[2]] = (i, m[3], "neg", m[4], None, m[1], "", m[5])
    if not steps:
        return text
    formula = {}

    def operand(x: str, kind: str):
        if x.startswith("%"):
            s = steps.get(x)
            return formula[x] if s and s[1] == kind and uses[x] == 2 and x in formula else x
        try:
            return number(x, False)
        except ValueError:
            return x

    plain = {}                                      # the same formulas as they were written
    inner = set()
    for name, (i, kind, op, a, b, *_) in steps.items():
        x, y = operand(a, kind), None if b is None else operand(b, kind)
        for z in (a, b):
            if z in formula and uses[z] == 2:
                inner.add(z)
        formula[name] = oldfold.fold(op, x, y, CUT[kind])
        p, q = plain.get(a, x) if a in inner else x, plain.get(b, y) if b in inner else y
        plain[name] = (op, p, q)
    more = {}
    for name, (i, kind, op, a, b, space, meta, rest) in steps.items():
        if name in inner or formula[name] == plain[name]:
            continue
        if tell and factors(formula[name]) > 4:
            tell(f"{factors(formula[name])} factors: {rest.strip()}")
        note = re.sub(r"^\s*#\d+", "", rest)          # for what is no call
        new, count = [], [0]
        meta = meta or 'metadata !"round.dynamic", metadata !"fpexcept.ignore"'

        def write(x, to=None):
            if isinstance(x, Fraction):
                return constant(x) if to is None else new.append(f"{space}{to} = bitcast {kind} {constant(x)} to {kind}{note}")
            if not isinstance(x, tuple):
                return x if to is None else new.append(f"{space}{to} = bitcast {kind} {x} to {kind}{note}")
            if x[0] == "2":
                x = ("*", x[1], Fraction(2))
            parts = [write(y) for y in x[1:] if y is not None]
            if to is None:
                count[0] += 1
                to = f"%old{name[1:]}.{count[0]}"
            if x[0] == "neg":
                new.append(f"{space}{to} = fneg {kind} {parts[0]}{note}")
            else:
                new.append(f"{space}{to} = call {kind} @llvm.experimental.constrained.{NAME[x[0]]}.f{32 if kind == 'float' else 64}({kind} {parts[0]}, {kind} {parts[1]}, {meta}){rest}")
            return to
        write(formula[name], name)
        more[i] = "\n".join(new)
    return "\n".join(more.get(i, line) for i, line in enumerate(lines))


def factors(x) -> int:
    return factors(x[1]) + factors(x[2]) if oldfold.is_op(x, "*") else 1


def divisions(ir: str) -> str:
    """the divisions and square roots of single precision that are left as calls of ours"""
    if re.search(r"constrained\.\w+\.v\d", ir):
        raise ValueError("several numbers at once")
    ir, n = re.subn(CALL % ("fdiv", r"((?:[^(),]|\([^()]*\))+)".join([", ", ""])), r"@ps2_fdiv(\1, \2)", ir)
    ir, k = re.subn(CALL % ("sqrt", ""), r"@ps2_sqrtf(\1)", ir)
    return ir + ("\ndeclare float @ps2_fdiv(float, float)\n" if n and "@ps2_fdiv(float noundef" not in ir else "") + ("\ndeclare float @ps2_sqrtf(float)\n" if k and not re.search(r"(declare|define)[^\n]* @ps2_sqrtf\(", ir) else "")


# What an x86 processor does otherwise than the Mac's, whose results count:
# - a number too large for an integer gives the nearest one there (no number: 0), here always 80000000. Into a short integer both convert by way of 32 bits with a sign (what does not fit loses
#   its upper bits, as on the PS2; the Mac's compiler takes for granted that it fits, and leaves them where the result is used as an int at once);
# - an integer divided by 0 is 0 and leaves everything as the remainder, 80000000 / -1 is 80000000. Here both stop the program;
# - both take a shift by the lower 5 or 6 bits of the distance. The compiler only promises that when the code says so;
# - a function that returns a short or a char fills the whole register with it. Some files call such a function as one that returns an int; on Linux they would get the upper bits of
#   something else;
# - 0.0 / 0.0 is no number on both, but with another sign: what the C library returns for the root of a negative number, and the PS2's division makes the largest number of it, with that sign
#   (ps2_ddiv in platform/numbers.cpp).
TO_INTEGER = re.compile(r"(?m)^(\s*)(%\S+) = (?:(?:tail |notail |musttail )?call (?:\w+ )*?i\d+ @llvm\.experimental\.constrained\.(fpto[su]i)\.i(\d+)\.f\d+\((float|double) ((?:[^(),]|\([^()]*\))+), metadata [^)]*\)"
                        r"|(fpto[su]i) (float|double) ([^,\n]+) to i(\d+))([^\n]*)$")
QUOTIENT = re.compile(r"(?m)^(\s*)(%\S+) = ([su])(div|rem) (?:exact )?(i\d+) ([^,\n]+), (%[^,\s]+)([^\n]*)$")
DISTANCE = re.compile(r"(?m)^(\s*)(%\S+) = (shl|lshr|ashr)((?: nuw| nsw| exact)*) i(32|64) ([^,\n]+), (%[^,\s]+)([^\n]*)$")

SHORT = re.compile(r"(?ms)^(define [^@\n]*?)(?:range\([^)]*\) )?(?:noundef )?(sign|zero)ext (i\d+) (@[^\n]*\{\n.*?^\}\n)")


def x86(ir: str) -> str:
    """the finished code with the results of the Mac's processor in these cases"""
    used = set()

    def to_integer(m):
        space, name, rest = m[1], m[2], m[11]
        operation, bits, kind, x = (m[3], int(m[4]), m[5], m[6]) if m[3] else (m[7], int(m[10]), m[8], m[9])
        through = bits if bits >= 32 else 32
        if bits < 32:
            operation = "fptosi"
        f = f"@llvm.{operation}.sat.i{through}.f{32 if kind == 'float' else 64}"
        used.add(f"declare i{through} {f}({kind})")
        call = lambda to: f"{space}{to} = call i{through} {f}({kind} {x}){rest}"  # noqa: E731
        if bits >= 32:
            return call(name)
        note = re.sub(r"^\s*#\d+", "", rest)
        whole = f"%whole{name[1:]}"
        return f"{call(whole)}\n{space}{name} = trunc i32 {whole} to i{bits}{note}"

    def quotient(m):
        space, name, sign, what, kind, a, b, note = m.groups()
        part = lambda n: f"%by{name[1:]}.{n}"  # noqa: E731
        out = [f"{part('none')} = icmp eq {kind} {b}, 0"]
        bad = part("none")
        if sign == "s":
            out += [f"{part('minus')} = icmp eq {kind} {b}, -1", f"{part('bad')} = or i1 {part('none')}, {part('minus')}"]
            bad = part("bad")
        out += [f"{part('safe')} = select i1 {bad}, {kind} 1, {kind} {b}", f"{part('first')} = {sign}{what} {kind} {a}, {part('safe')}"]
        last = part("first")
        if sign == "s" and what == "div":
            out += [f"{part('turned')} = sub {kind} 0, {last}", f"{part('right')} = select i1 {part('minus')}, {kind} {part('turned')}, {kind} {last}"]
            last = part("right")
        out.append(f"{name} = select i1 {part('none')}, {kind} {'0' if what == 'div' else a}, {kind} {last}")
        return "\n".join(space + x + note for x in out)

    def distance(m):
        space, name, way, flags, bits, a, b, note = m.groups()
        return f"{space}%far{name[1:]} = and i{bits} {b}, {int(bits) - 1}{note}\n{space}{name} = {way}{flags} i{bits} {a}, %far{name[1:]}{note}"

    def short(m):
        count = [0]

        def leave(r):
            count[0] += 1
            return f"{r[1]}%filled.{count[0]} = {m[2][0]}ext {m[3]} {r[2]} to i32{r[3]}\n{r[1]}ret i32 %filled.{count[0]}{r[3]}"
        head, body = m[4].split("\n", 1)
        return f"{m[1]}i32 {head.replace(' returned ', ' ')}\n" + re.sub(rf"(?m)^(\s*)ret {m[3]} ([^,\n]+)([^\n]*)$", leave, body)

    ir, n = re.subn(r"@llvm\.experimental\.constrained\.fdiv\.f64\((double [^,()]+, double [^,()]+), metadata [^)]*\)", r"@ps2_ddiv(\1)", ir)
    if n:
        used.add("declare double @ps2_ddiv(double, double)")
    ir = SHORT.sub(short, DISTANCE.sub(distance, QUOTIENT.sub(quotient, TO_INTEGER.sub(to_integer, ir))))
    if m := re.search(r"(?m)^[^;\n]*(?:= (?:call|tail call)[^\n]*constrained\.(?:fpto[su]i|fdiv)|= fpto[su]i |= [su](?:div|rem) [^\n]*, %(?!by)|\bx86_fp80\b)[^\n]*$", ir):
        raise ValueError("not known how this has to be on an x86 processor: " + m[0].strip())
    return ir + "\n" + "\n".join(sorted(x for x in used if x.split("(")[0] not in ir.split("\ndeclare ", 1)[-1])) + "\n"


@lru_cache(None)
def cut(number: str, single: bool) -> str:
    kind, bits, digits = ("<f", "<I", 9) if single else ("<d", "<Q", 17)
    want = Fraction(number)
    try:
        b = struct.unpack(bits, struct.pack(kind, float(number)))[0]
    except OverflowError:
        return number
    value = lambda b: struct.unpack(kind, struct.pack(bits, b))[0]  # noqa: E731
    infinity = 0x7F800000 if single else 0x7FF << 52
    if 0 < b <= infinity:
        b = min(b, infinity - 1)
        while Fraction(value(b)) > want:
            b -= 1
        while b + 1 < infinity and Fraction(value(b + 1)) <= want:
            b += 1
    text = f"{value(b):.{digits}g}"
    return text if re.search(r"[.e]", text) else text + ".0"


def constants(text: str, single=False) -> str:
    """`single`: a constant without an f is one of single precision, too"""
    return TOKEN.sub(lambda m: m[0] if not m[1] else cut(m[1], single or bool(m[2])) + m[2], text)


def compile(command: list, cwd=None):
    """like subprocess.run(command): (return code, messages)"""
    i, o = command.index("-c"), command.index("-o")
    source, target = command[i + 1], command[o + 1]
    rest = [x for k, x in enumerate(command) if k not in (i, i + 1, o, o + 1)]
    r = subprocess.run([*rest, "-E", source], cwd=cwd, capture_output=True, text=True, errors="surrogateescape")
    if r.returncode:
        return r.returncode, r.stderr
    flags, skip = [], False
    for x in rest:                      # what only the preprocessor wants
        if skip or x in ("-MF", "-include"):
            skip = not skip
        elif not x.startswith(("-I", "-D", "-MMD", "-nostdinc")):
            flags.append(x)
    language = "cpp-output" if source.endswith(".c") else "c++-cpp-output"
    run = lambda *c, text: subprocess.run([flags[0], *c], cwd=cwd, input=text, capture_output=True, text=True, errors="surrogateescape")  # noqa: E731
    # Linux's sqrtf() leaves a note about numbers below zero, so the compiler would call it where the Mac's takes the processor's square root, which divisions() is looking for.
    here = [] if sys.platform == "darwin" else ["-fno-math-errno"]
    p = run(*flags[1:], *here, "-frounding-math", "-Xclang", "-disable-llvm-passes", "-fno-vectorize", "-fno-slp-vectorize", "-x", language, "-S", "-emit-llvm", "-", "-o", "-", text=constants(r.stdout, SINGLE.search(source)))
    if p.returncode:
        return p.returncode, p.stderr
    first = p.stdout
    # Arrays in a function begin at a multiple of 16, as with the old compiler: what the game saves into one it reads back from another, at addresses that it rounds up to multiples of 8
    first = re.sub(r"( = alloca \[\d+ x [^\n]*?\], align )[1248]\b", r"\g<1>16", first)
    if not re.search(r"/libm/|/libc/", source):         # the C library was made without -ffast-math
        first = arranged(first, (lambda s: sys.stderr.write(f"{source}: {s}\n")) if os.environ.get("ARRANGED") else None)
    missing = [f"declare {k} @llvm.experimental.constrained.{o}.f{b}({k}, {k}, metadata, metadata)" for k, b in (("float", 32), ("double", 64)) for o in SIGN if f"constrained.{o}.f{b}(" in first
               and f"declare {k} @llvm.experimental.constrained.{o}.f{b}(" not in first]
    p = run("-O1", "-fno-vectorize", "-fno-slp-vectorize", "-Wno-everything", "-x", "ir", "-S", "-emit-llvm", "-", "-o", "-", text=first + "\n" + "\n".join(missing) + "\n")
    if p.returncode:
        return p.returncode, p.stderr
    try:
        for _ in range(20):                     # what was known gives something else that is known
            ir, n = KNOWN.subn(known, p.stdout)
            if not n or ir == p.stdout:
                break
            p = run("-O1", "-fno-vectorize", "-fno-slp-vectorize", "-Wno-everything", "-x", "ir", "-S", "-emit-llvm", "-", "-o", "-", text=ir)
            if p.returncode:
                return p.returncode, p.stderr
        ir = divisions(ir)
        if re.search(r'(?m)^target triple = "(x86_64|i\d86)', ir):
            ir = x86(ir)
    except ValueError as e:
        return 1, f"{source}: {e}"
    parts = [x for x in flags if x in ("-ffunction-sections", "-fdata-sections")]          # the last step is the one that knows them
    p = run("-O1", *parts, "-Wno-everything", "-x", "ir", "-c", "-", "-o", target, text=ir)
    return p.returncode, p.stderr


if __name__ == "__main__":
    code, messages = compile(sys.argv[1:])
    sys.stderr.write(messages)
    sys.exit(code)
