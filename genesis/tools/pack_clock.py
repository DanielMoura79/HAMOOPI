#!/usr/bin/env python3
"""Pack the round-clock digits.

Desktop draws spr_num_0.png through spr_num_9.png, each 40x40, at
(290, 0) and (310, 0) on the doubled HUD. Half of that is 20x20 at
(145, 0) and (155, 0). Index 0 is transparent. The digits use the Ryu
palette already loaded in PAL2.
"""

import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_pips
import pack_state

ROOT = pack_state.ROOT
DIGITS = [ROOT / "data" / "system" / f"spr_num_{n}.png" for n in range(10)]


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


def read_digit(path):
    data = Path(path).read_bytes()
    pos = 8
    color_type = None
    while pos < len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        tag = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b"IHDR":
            color_type = chunk[9]
            break
    if color_type == 3:
        return pack_pips.read_indexed(path)
    return read_rgba(path)


def pack():
    palette = pack_pips.load_palette()
    cell = 24
    sheet = bytearray(cell * 10 * cell)
    for number, path in enumerate(DIGITS):
        width, height, pixels, transparent = read_digit(path)
        tile, tile_h, indices, opaque = pack_pips.shrink(width, height, pixels, transparent, palette)
        if tile != cell or tile_h != cell:
            raise SystemExit(f"{path.name} packed to {tile}x{tile_h}, expected {cell}")
        for y in range(cell):
            src = y * cell
            dst = y * (cell * 10) + number * cell
            sheet[dst:dst + cell] = indices[src:src + cell]
        print(f"clock {number}: opaque {opaque}")
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    pack_state.write_indexed(gfx / "clock.png", cell * 10, cell, sheet, palette)
    (pack_state.OUT_RES / "clock.res").write_text(
        f'SPRITE clock "gfx/clock.png" {cell // 8} {cell // 8} NONE 0\n'
    )
    print(f"clock: 10 frames, {cell}x{cell}")


if __name__ == "__main__":
    pack()
