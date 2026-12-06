"""Makes the tileable water texture used by the scrolling pond.

    python3 generator/make_water_texture.py

Writes scenefiles/forest/textures/water.png (256 x 256).

The picture is a sum of sine waves whose frequencies are whole numbers, so the
left edge matches the right edge and the top matches the bottom. That is what
lets the texture wrap around forever while it scrolls (the ray tracer wraps
texture coordinates with a modulo).

Only the standard library is used; the PNG is written by hand with zlib.
"""
import math
import os
import struct
import zlib

SIZE = 256
OUT = "scenefiles/forest/textures/water.png"

# (x frequency, y frequency, amplitude, phase): whole numbers of waves per tile
WAVES = [
    (3, 2, 1.00, 0.0),
    (5, -4, 0.60, 1.7),
    (-8, 3, 0.45, 4.1),
    (11, 9, 0.30, 2.4),
    (2, -7, 0.50, 5.3),
]
DEEP = (0.10, 0.36, 0.62) # color in the troughs
SHALLOW = (0.22, 0.62, 0.88) # color on the crests
FOAM = (0.85, 0.95, 1.00) # thin bright lines on the sharpest crests


def height(x, y):
    """Wave height at (x, y) in [0, 1) (the tile coordinates)."""
    # a small warp of the coordinates makes the ripples look less like a grid
    wx = x + 0.015 * math.sin(2 * math.pi * 4 * y)
    wy = y + 0.015 * math.sin(2 * math.pi * 3 * x)
    total = sum(a * math.sin(2 * math.pi * (fx * wx + fy * wy) + ph)
                for fx, fy, a, ph in WAVES)
    return total / sum(w[2] for w in WAVES) # about [-1, 1]


def color(h):
    t = (h + 1) / 2 # [0, 1]
    c = [DEEP[i] + (SHALLOW[i] - DEEP[i]) * t for i in range(3)]
    if t > 0.82: # foam only on the highest crests
        f = min(1.0, (t - 0.82) / 0.12) * 0.55
        c = [c[i] + (FOAM[i] - c[i]) * f for i in range(3)]
    return [max(0, min(255, int(v * 255))) for v in c]


def write_png(path, rows, size):
    def chunk(tag, data):
        body = tag + data
        return (struct.pack(">I", len(data)) + body
                + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF))
    raw = b"".join(b"\x00" + bytes(row) for row in rows) # filter byte 0 per row
    png = (b"\x89PNG\r\n\x1a\n"
           + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0))
           + chunk(b"IDAT", zlib.compress(raw, 9))
           + chunk(b"IEND", b""))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(png)


def main():
    rows = []
    for j in range(SIZE):
        row = []
        for i in range(SIZE):
            row += color(height(i / SIZE, j / SIZE))
        rows.append(row)
    write_png(OUT, rows, SIZE)
    print("wrote", OUT)


if __name__ == "__main__":
    main()
