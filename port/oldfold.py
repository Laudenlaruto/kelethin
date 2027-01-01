"""How the PS2's compiler (ee-gcc 2.96 with -ffast-math) arranges a calculation with floating point numbers before it makes instructions of it. Every step is cut off, so another order gives
another last digit. Found by asking the compiler itself: port/oldfold_test.py puts random formulas to it.

- a / C becomes a * (1 / C).
- Constants within one sum are put together: a + C1 + C2 = a + (C1 + C2), a - (b - C) = (a - b) + C; but only plus with plus and minus with minus.
- a * 2 becomes a + a, and no longer counts as a product.
- Products of four and more factors are put into pairs: ((a * b) * c) * d = (a * d) * (c * b).

A formula is a tuple (operation, left, right), a Fraction (a constant) or anything else (what is calculated elsewhere). One expression of the source is one formula; what goes through a variable is not."""
from fractions import Fraction


def is_op(x, op=None):
    return isinstance(x, tuple) and x[0] in ("+", "-", "*", "/", "neg", "2") and (op is None or x[0] == op)


def known(x):
    return isinstance(x, Fraction)


def fold(op, a, b=None, cut=lambda v: v):
    """the formula a op b, of parts that are arranged already; `cut` makes a number of the type out of a Fraction"""
    again = lambda o, x, y=None: fold(o, x, y, cut)  # noqa: E731
    if op == "neg":
        return -a if known(a) else a[1] if is_op(a, "neg") else ("-", a[2], a[1]) if is_op(a, "-") else ("neg", a)
    if op == "/" and known(b) and b:            # of a constant, too: 1.3f / 0.7f is 1.3f * (1 / 0.7f)
        return again("*", a, cut(1 / b))
    if known(a) and known(b) and op != "/":
        return cut({"+": lambda: a + b, "-": lambda: a - b, "*": lambda: a * b}[op]())
    if op in "+*" and known(a):
        a, b = b, a
    if op == "/":
        return (op, a, b)
    if op == "*":
        if known(b) and b == 0:
            return b
        if known(b) and b == 1:
            return a
        if known(b) and b == 2:                 # a + a, which is no product any more
            return ("2", a)
        return product(a, b, cut)
    if is_op(b, "neg"):
        return again("-" if op == "+" else "+", a, b[1])
    if known(b) and b == 0:
        return a
    if op == "-" and known(a) and a == 0:
        return ("neg", b)
    return total(op, a, b, cut)


def product(a, b, cut):
    pair = lambda x, y: fold("*", x, y, cut) if known(x) or known(y) else ("*", x, y)  # noqa: E731
    if is_op(a, "*") and is_op(b, "*"):
        left, right = fold("*", a[1], b[1], cut), fold("*", a[2], b[2], cut)
        if is_op(left, "*") and (is_op(left[1], "*") or is_op(left[2], "*")) and is_op(right, "*"):
            if is_op(left[1], "*"):
                p, q, r = left[1][1], left[1][2], left[2]
                return ("*", ("*", pair(p, r), right), q)
            return ("*", ("*", pair(left[1], left[2][1]), right), left[2][2])
        return pair(left, right)
    if is_op(b, "*"):                           # the same from the other side; what stands left stays left
        a, b = b, a
        given = ("*", b, a)
        first = lambda x: pair(b, x)  # noqa: E731
    else:
        given = ("*", a, b)
        first = lambda x: pair(x, b)  # noqa: E731
    if not is_op(a, "*"):
        return given
    u, v = a[1], a[2]
    if is_op(u, "*"):
        p, q = u[1], u[2]
        if is_op(v, "*"):
            return ("*", ("*", first(p), v), q)
        return pair(first(p), pair(v, q))
    if is_op(v, "*"):
        return ("*", first(u), v)
    return given


def total(op, a, b, cut):
    def split(x):
        """(sign, what varies), the constant"""
        if known(x):
            return None, x
        if is_op(x, op):
            if known(x[2]):
                return (1, x[1]), x[2] if op == "+" else -x[2]
            if known(x[1]):
                return (1 if op == "+" else -1, x[2]), x[1]
        return (1, x), None

    (v0, c0), (v1, c1) = split(a), split(b)
    if op == "-":
        v1, c1 = v1 and (-v1[0], v1[1]), None if c1 is None else -c1
    if sum(x is not None for x in (v0, v1, c0, c1)) < 3:
        return (op, a, b)
    constant = cut((c0 or 0) + (c1 or 0))
    varies = [v for v in (v0, v1) if v]
    if len(varies) == 2:
        (s, x), (t, y) = varies
        if s < 0 and t < 0:
            opposite = ("-", fold("neg", y), x) if is_op(y, "-") and not is_op(x, "-") else ("-", fold("neg", x), y)
            return ("+", opposite, constant) if constant else opposite
        varies = [(1, ("+", x, y) if s == t else ("-", x, y) if s > 0 else ("-", y, x))]
    s, x = varies[0]
    if s < 0:
        return ("-", constant, x)
    return x if constant == 0 else ("+", x, constant)
