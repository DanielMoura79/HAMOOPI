#!/usr/bin/env python3
"""Pack the FIGHT splash.

Desktop draws data/system/spr_splash_fight.png (400x150) at (120, 100).
The ROM keeps the opaque letters, scales them into a 160x48 cell, and
paints them with palette 0 colors that are already loaded. Index 0 is
transparent. Index 14 is the black outline.
"""

import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_state

ROOT = pack_state.ROOT
SRC = ROOT / "data" / "system" / "spr_splash_fight.png"
CELL_W = 160
CELL_H = 48

# Palette 0, in the order main.c loads it. Index 0 is sprite-transparent.
PAL0 = [
    (0x00, 0x00, 0x00),
    (0xC0, 0x20, 0x20),
    (0xF0, 0xD0, 0x40),
    (0xFF, 0x33, 0x33),
    (0xFF, 0x66, 0x44),
    (0xFF, 0xAA, 0x99),
    (0xFF, 0xDD, 0xBB),
    (0xFF, 0x88, 0x66),
    (0xFF, 0xFF, 0x99),
    (0xFF, 0xFF, 0xCC),
    (0xFF, 0xFF, 0xFF),
    (0xFF, 0xDD, 0x66),
    (0xB3, 0xD7, 0xFF),
    (0x7C, 0x67, 0x48),
    (0x00, 0x00, 0x00),
    (0xFF, 0xFF, 0xFF),
]


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def load_pixels(path):
    data = Path(path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit(f"{path} is not a PNG")
    pos = 8
    width = height = bit_depth = color_type = None
    plte = None
    trns = b""
    idat = b""
    while pos < len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        tag = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b"IHDR":
            width, height, bit_depth, color_type = struct.unpack(">IIBB", chunk[:10])
        elif tag == b"PLTE":
            plte = [tuple(chunk[i:i + 3]) for i in range(0, len(chunk), 3)]
        elif tag == b"tRNS":
            trns = chunk
        elif tag == b"IDAT":
            idat += chunk
        elif tag == b"IEND":
            break
    if bit_depth != 8 or color_type not in (2, 3, 6):
        raise SystemExit(f"{path} must be 8-bit RGB, indexed, or RGBA")
    raw = zlib.decompress(idat)
    channels = {2: 3, 3: 1, 6: 4}[color_type]
    stride = width * channels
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
                left = row[x - channels] if x >= channels else 0
                row[x] = (row[x] + left) & 255
        elif filt == 2:
            for x in range(stride):
                row[x] = (row[x] + prev[x]) & 255
        elif filt == 3:
            for x in range(stride):
                left = row[x - channels] if x >= channels else 0
                row[x] = (row[x] + ((left + prev[x]) // 2)) & 255
        elif filt == 4:
            for x in range(stride):
                a = row[x - channels] if x >= channels else 0
                b = prev[x]
                c = prev[x - channels] if x >= channels else 0
                row[x] = (row[x] + paeth(a, b, c)) & 255
        elif filt != 0:
            raise SystemExit(f"unsupported PNG filter {filt}")
        rows.append(row)
        prev = row
    pixels = []
    for row in rows:
        for x in range(width):
            if color_type == 6:
                pixels.append(tuple(row[x * 4:x * 4 + 4]))
            elif color_type == 2:
                r, g, b = row[x * 3:x * 3 + 3]
                pixels.append((r, g, b, 255))
            else:
                idx = row[x]
                r, g, b = plte[idx]
                alpha = trns[idx] if idx < len(trns) else 255
                pixels.append((r, g, b, alpha))
    return width, height, pixels


def nearest(rgb):
    best_i = 1
    best_d = 1 << 30
    for i in range(1, 16):
        pr, pg, pb = PAL0[i]
        d = (rgb[0] - pr) ** 2 + (rgb[1] - pg) ** 2 + (rgb[2] - pb) ** 2
        if d < best_d:
            best_d = d
            best_i = i
    return best_i


def opaque_box(width, height, pixels):
    left, top, right, bottom = width, height, 0, 0
    found = False
    for y in range(height):
        for x in range(width):
            if not pack_state.opaque(pixels[y * width + x]):
                continue
            found = True
            left = min(left, x)
            top = min(top, y)
            right = max(right, x + 1)
            bottom = max(bottom, y + 1)
    if not found:
        raise SystemExit("splash has no opaque pixels")
    return left, top, right, bottom


def scale_box(width, height, pixels, box, cell_w=CELL_W, cell_h=CELL_H):
    left, top, right, bottom = box
    src_w = right - left
    src_h = bottom - top
    fit = min(cell_w / src_w, cell_h / src_h)
    dest_w = max(1, int(src_w * fit))
    dest_h = max(1, int(src_h * fit))
    origin_x = (cell_w - dest_w) // 2
    origin_y = (cell_h - dest_h) // 2
    cell = bytearray(cell_w * cell_h)
    for y in range(dest_h):
        for x in range(dest_w):
            x0 = left + int(x * src_w / dest_w)
            x1 = left + int((x + 1) * src_w / dest_w)
            y0 = top + int(y * src_h / dest_h)
            y1 = top + int((y + 1) * src_h / dest_h)
            if x1 <= x0:
                x1 = x0 + 1
            if y1 <= y0:
                y1 = y0 + 1
            total = [0, 0, 0]
            count = 0
            for sy in range(y0, min(y1, height)):
                for sx in range(x0, min(x1, width)):
                    pixel = pixels[sy * width + sx]
                    if not pack_state.opaque(pixel):
                        continue
                    total[0] += pixel[0]
                    total[1] += pixel[1]
                    total[2] += pixel[2]
                    count += 1
            if count * 2 < (x1 - x0) * (y1 - y0):
                continue
            rgb = (total[0] // count, total[1] // count, total[2] // count)
            cell[(origin_y + y) * cell_w + (origin_x + x)] = nearest(rgb)
    return cell, dest_w, dest_h


def main():
    width, height, pixels = load_pixels(SRC)
    cell, dest_w, dest_h = scale_box(width, height, pixels, opaque_box(width, height, pixels))
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    pack_state.write_indexed(gfx / "splash_fight.png", CELL_W, CELL_H, cell, PAL0)
    (pack_state.OUT_RES / "splash_fight.res").write_text(
        f'SPRITE splash_fight "gfx/splash_fight.png" {CELL_W // 8} {CELL_H // 8} NONE 0\n'
    )
    print(f"splash_fight: {dest_w}x{dest_h} in a {CELL_W}x{CELL_H} cell")


if __name__ == "__main__":
    main()
