"""Writes the PNG fixtures of tests/unit/region_test.cpp (plan map-outdoor): indexed PNGs whose rows use every PNG
filter (none, sub, up, average, paeth) in turn, at 8 and 2 bits, and a 16-bit grey one. PIL picks one filter for
all rows, so the rows are filtered here by hand.

    python3 tests/unit/data/make_png_fixtures.py
"""

import os
import struct
import zlib

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    return a if pa <= pb and pa <= pc else (b if pb <= pc else c)


def filtered(rows):
    """Each row (bytes) filtered by filter number row % 5, one byte a unit."""
    out = bytearray()
    prev = bytes(len(rows[0]))
    for y, row in enumerate(rows):
        f = y % 5
        out.append(f)
        for i, x in enumerate(row):
            a = row[i - 1] if i > 0 else 0
            b = prev[i]
            c = prev[i - 1] if i > 0 else 0
            pred = [0, a, b, (a + b) // 2, paeth(a, b, c)][f]
            out.append((x - pred) & 0xFF)
        prev = row
    return bytes(out)


def indexed(path, grid, bits):
    h, w = grid.shape
    rows = []
    for y in range(h):
        acc, n, row = 0, 0, bytearray()
        for x in range(w):
            acc = (acc << bits) | int(grid[y, x])
            n += bits
            if n == 8:
                row.append(acc)
                acc, n = 0, 0
        if n:
            row.append(acc << (8 - n))
        rows.append(bytes(row))
    palette = bytes(v for i in range(1 << bits) for v in (i * 40 % 256, 100, 200))
    data = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, bits, 3, 0, 0, 0))
    data += chunk(b"PLTE", palette) + chunk(b"IDAT", zlib.compress(filtered(rows))) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(data)


def main():
    # index = (x * 3 + y * 5) % levels: every row differs from the one above and its own left neighbour.
    y, x = np.mgrid[0:10, 0:7]
    indexed(os.path.join(HERE, "indexed8.png"), (x * 3 + y * 5) % 251, 8)
    indexed(os.path.join(HERE, "indexed2.png"), (x * 3 + y * 5) % 4, 2)
    grey = ((x * 1000 + y * 7000) % 65536).astype(np.uint16)
    Image.fromarray(grey).save(os.path.join(HERE, "grey16.png"))
    Image.fromarray((x * 20).astype(np.uint8)).save(os.path.join(HERE, "grey8.png"))


if __name__ == "__main__":
    main()
