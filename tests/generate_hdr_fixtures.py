#!/usr/bin/env python3
"""Generate tiny Radiance RGBE environments used by the C++ tests."""

import math
import struct
from pathlib import Path


def write_hdr(path: Path, width: int, height: int, pixel):
    with path.open("wb") as f:
        f.write(b"#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n")
        f.write(f"-Y {height} +X {width}\n".encode("ascii"))
        for y in range(height):
            for x in range(width):
                r, g, b = pixel(x, y, width, height)
                value = max(r, g, b)
                if value <= 1.0e-12:
                    f.write(b"\x00\x00\x00\x00")
                    continue
                exponent = math.floor(math.log(value, 2.0)) + 1
                scale = 256.0 / (2.0 ** exponent)
                f.write(bytes((
                    min(255, int(r * scale)),
                    min(255, int(g * scale)),
                    min(255, int(b * scale)),
                    exponent + 128,
                )))


def constant(x, y, width, height):
    return (2.0, 1.0, 0.5)


def directional(x, y, width, height):
    theta = math.pi * (y + 0.5) / height
    phi = 2.0 * math.pi * (x + 0.5) / width - math.pi
    direction = (
        math.sin(theta) * math.cos(phi),
        math.cos(theta),
        math.sin(theta) * math.sin(phi),
    )
    # A bright lobe centered on +X, with a dim blue base everywhere else.
    lobe = max(0.0, direction[0]) ** 24
    return (0.05 + 12.0 * lobe, 0.05 + 8.0 * lobe, 0.08 + 2.0 * lobe)


root = Path(__file__).parent / "assets"
root.mkdir(exist_ok=True)
write_hdr(root / "constant.hdr", 32, 16, constant)
write_hdr(root / "directional.hdr", 64, 32, directional)
