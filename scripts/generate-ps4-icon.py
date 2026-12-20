#!/usr/bin/env python3
"""Generate a deterministic 512x512 opaque RGB icon for the PS4 sandbox PKG."""
import pathlib
import struct
import sys
import zlib

SIZE = 512


def chunk(kind, payload):
    body = kind + payload
    return struct.pack(">I", len(payload)) + body + struct.pack(">I", zlib.crc32(body) & 0xffffffff)


def pixel(x, y):
    # Deep navy background with a subtle cyan center glow.
    dx, dy = x - 256, y - 250
    glow = max(0, 1.0 - ((dx * dx + dy * dy) ** 0.5) / 390)
    base = (10, 18, 34)
    rgb = [int(base[i] + (i == 1) * 20 * glow + (i == 2) * 34 * glow) for i in range(3)]

    # A bright wireframe-style isometric sandbox cube.
    lines = [
        ((256, 112), (370, 178)), ((370, 178), (370, 310)),
        ((370, 310), (256, 376)), ((256, 376), (142, 310)),
        ((142, 310), (142, 178)), ((142, 178), (256, 112)),
        ((142, 178), (256, 244)), ((370, 178), (256, 244)),
        ((256, 244), (256, 376)),
    ]
    for (x1, y1), (x2, y2) in lines:
        vx, vy = x2 - x1, y2 - y1
        t = max(0.0, min(1.0, ((x - x1) * vx + (y - y1) * vy) / float(vx * vx + vy * vy)))
        dist2 = (x - (x1 + t * vx)) ** 2 + (y - (y1 + t * vy)) ** 2
        if dist2 <= 3.2 ** 2:
            rgb = [35, 210, 245]
    # Three small square "spawn" nodes.
    for cx, cy in ((256, 112), (142, 310), (370, 310)):
        if abs(x - cx) <= 6 and abs(y - cy) <= 6:
            rgb = [235, 250, 255]
    return bytes(max(0, min(255, c)) for c in rgb)


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: generate-ps4-icon.py <output.png>")
    out = pathlib.Path(sys.argv[1])
    rows = []
    for y in range(SIZE):
        row = bytearray([0])
        for x in range(SIZE):
            row.extend(pixel(x, y))
        rows.append(bytes(row))
    raw = b"".join(rows)
    png = (b"\x89PNG\r\n\x1a\n" +
           chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 2, 0, 0, 0)) +
           chunk(b"IDAT", zlib.compress(raw, 9)) +
           chunk(b"IEND", b""))
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(png)
    print(f"Generated opaque RGB {SIZE}x{SIZE} PS4 icon: {out}")


if __name__ == "__main__":
    main()
