#!/usr/bin/env python3
"""Several pictures on one sheet, each at half its size: sheet.py OUT.png COLUMNS IN.png..."""
import struct
import sys
import zlib


def read(path):
    d = open(path, "rb").read()
    i, idat, w, h = 8, b"", 0, 0
    while i < len(d):
        n, = struct.unpack(">I", d[i:i + 4])
        kind, body = d[i + 4:i + 8], d[i + 8:i + 8 + n]
        if kind == b"IHDR":
            w, h = struct.unpack(">II", body[:8])
        if kind == b"IDAT":
            idat += body
        i += 12 + n
    raw, step, out, before = zlib.decompress(idat), w * 4, [], bytes(w * 4)
    for y in range(h):
        kind, line = raw[y * (step + 1)], bytearray(raw[y * (step + 1) + 1:(y + 1) * (step + 1)])
        for x in range(step if kind else 0):
            left, up = line[x - 4] if x >= 4 else 0, before[x]
            line[x] = (line[x] + (left if kind == 1 else up if kind == 2 else (left + up) // 2)) & 255
        out.append(line)
        before = line
    return w, h, out


def main():
    columns, files = int(sys.argv[2]), sys.argv[3:]
    pictures = [read(f) for f in files]
    w, h = pictures[0][0] // 2, pictures[0][1] // 2
    rows = [bytearray(w * columns * 3) for _ in range(h * -(-len(files) // columns))]
    for i, (_, _, p) in enumerate(pictures):
        for y in range(h):
            a, b, to = p[2 * y], p[2 * y + 1], rows[i // columns * h + y]
            for x in range(w):
                for c in range(3):
                    to[(i % columns * w + x) * 3 + c] = (a[8 * x + c] + a[8 * x + 4 + c] + b[8 * x + c] + b[8 * x + 4 + c]) // 4
    part = lambda k, d: struct.pack(">I", len(d)) + k + d + struct.pack(">I", zlib.crc32(k + d))  # noqa: E731
    open(sys.argv[1], "wb").write(b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", w * columns, len(rows), 8, 2, 0, 0, 0)) +
                                  part(b"IDAT", zlib.compress(b"".join(b"\0" + bytes(r) for r in rows))) + part(b"IEND", b""))


if __name__ == "__main__":
    main()
