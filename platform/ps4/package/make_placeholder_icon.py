#!/usr/bin/env python3
"""Create a simple 512x512, opaque, 24-bit PNG for packaging smoke tests.

This is intentionally a neutral placeholder, not Pokémon artwork or a final
product icon. The final app should replace it with original artwork.
"""
import struct
import sys
import zlib

WIDTH = HEIGHT = 512
OUT = sys.argv[1] if len(sys.argv) > 1 else "icon0.png"


def chunk(kind, data):
    body = kind + data
    return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)


rows = []
for y in range(HEIGHT):
    row = bytearray([0])
    for x in range(WIDTH):
        # Deep blue background with a restrained gold inset border and center mark.
        border = 18 <= x < 494 and 18 <= y < 494 and (
            x < 27 or x >= 485 or y < 27 or y >= 485
        )
        mark = (210 <= x < 302 and 225 <= y < 287) or (
            242 <= x < 270 and 190 <= y < 322
        )
        if border:
            row.extend((224, 184, 72))
        elif mark:
            row.extend((245, 245, 245))
        else:
            row.extend((22, 35, 66))
    rows.append(bytes(row))

raw = b"".join(rows)
png = (
    b"\x89PNG\r\n\x1a\n"
    + chunk(b"IHDR", struct.pack(">IIBBBBB", WIDTH, HEIGHT, 8, 2, 0, 0, 0))
    + chunk(b"IDAT", zlib.compress(raw, 9))
    + chunk(b"IEND", b"")
)
with open(OUT, "wb") as f:
    f.write(png)
