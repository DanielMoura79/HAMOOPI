#!/usr/bin/env python3
"""Pack readable, pixel-aligned round-clock and special-stock digits."""

import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_pips
import pack_state

DIGITS = (
    ("01110", "11011", "11011", "11011", "11011", "11011", "01110"),
    ("00100", "01100", "00100", "00100", "00100", "00100", "01110"),
    ("01110", "11011", "00011", "00110", "01100", "11000", "11111"),
    ("11110", "00011", "00011", "01110", "00011", "00011", "11110"),
    ("00011", "00111", "01111", "11011", "11111", "00011", "00011"),
    ("11111", "11000", "11000", "11110", "00011", "11011", "01110"),
    ("01110", "11000", "11000", "11110", "11011", "11011", "01110"),
    ("11111", "00011", "00011", "00110", "00110", "01100", "01100"),
    ("01110", "11011", "11011", "01110", "11011", "11011", "01110"),
    ("01110", "11011", "11011", "01111", "00011", "00011", "01110"),
)


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def read_rgba(path):
    data = Path(path).read_bytes()
    pos = 8
    width = height = None
    idat = b""
    while pos < len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        tag = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b"IHDR":
            width, height, bit_depth, color_type = struct.unpack(">IIBB", chunk[:10])
            if bit_depth != 8 or color_type != 6:
                raise SystemExit(f"{path} is not 8-bit RGBA")
        elif tag == b"IDAT":
            idat += chunk
        elif tag == b"IEND":
            break
    raw = zlib.decompress(idat)
    stride = width * 4
    rows = []
    index = 0
    prev = bytearray(stride)
    for _y in range(height):
        filt = raw[index]
        index += 1
        row = bytearray(raw[index:index + stride])
        index += stride
        if filt == 1:
            for x in range(stride):
                row[x] = (row[x] + (row[x - 4] if x >= 4 else 0)) & 255
        elif filt == 2:
            for x in range(stride):
                row[x] = (row[x] + prev[x]) & 255
        elif filt == 3:
            for x in range(stride):
                left = row[x - 4] if x >= 4 else 0
                row[x] = (row[x] + ((left + prev[x]) // 2)) & 255
        elif filt == 4:
            for x in range(stride):
                a = row[x - 4] if x >= 4 else 0
                b = prev[x]
                c = prev[x - 4] if x >= 4 else 0
                row[x] = (row[x] + paeth(a, b, c)) & 255
        elif filt != 0:
            raise SystemExit(f"unsupported PNG filter {filt} in {path}")
        rows.append(row)
        prev = row
    pixels = []
    transparent = []
    for row in rows:
        for x in range(width):
            i = x * 4
            r, g, b, a = row[i], row[i + 1], row[i + 2], row[i + 3]
            clear = a < 16 or (r > 250 and g < 8 and b > 250)
            transparent.append(clear)
            pixels.append((r, g, b))
    return width, height, pixels, transparent


def pack():
    cell = 16
    stride = cell * len(DIGITS)
    sheet = bytearray([1]) * (stride * cell)
    sheet[:stride] = bytes([10]) * stride
    sheet[-stride:] = bytes([4]) * stride
    for number, glyph in enumerate(DIGITS):
        for row, pixels in enumerate(glyph):
            # A 2x bitmap keeps the strokes sharp at native resolution.
            color = 7 if row <= 1 else 8 if row < 5 else 15
            for col, pixel in enumerate(pixels):
                if pixel == "1":
                    start = (1 + row * 2) * stride + number * cell + 3 + col * 2
                    sheet[start:start + 2] = bytes([color, color])
                    sheet[start + stride:start + stride + 2] = bytes([color, color])
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    pack_state.write_indexed(gfx / "clock.png", stride, cell, sheet, pack_pips.load_palette())
    (pack_state.OUT_RES / "clock.res").write_text('SPRITE clock "gfx/clock.png" 2 2 NONE 0\n')


if __name__ == "__main__":
    pack()
