#!/usr/bin/env python3
"""Pack the character-select miniatures.

SETUP.ini lists CharTemplate, RyuHD, and RyuSSF2T. Desktop draws each
000_01.png (32x32) at x 64, 128, and 192, y 400, on the 640-wide screen.
The ROM keeps a 16x16 face. Index 0 is transparent.
"""

import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_state

CELL = 16
ROSTER = ("CharTemplate", "RyuHD", "RyuSSF2T")


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def read_png(path):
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
    if color_type not in (2, 3, 6) or bit_depth not in (4, 8):
        raise SystemExit(f"{path} must be 4-bit indexed or 8-bit RGB, indexed, or RGBA")
    raw = zlib.decompress(idat)
    if color_type == 3:
        channels = 1
        stride = (width * bit_depth + 7) // 8
    elif color_type == 2:
        channels = 3
        stride = width * 3
    else:
        channels = 4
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
            raise SystemExit(f"unsupported PNG filter {filt} in {path}")
        rows.append(row)
        prev = row
    pixels = []
    for row in rows:
        if color_type == 3 and bit_depth == 4:
            for x in range(width):
                byte = row[x // 2]
                idx = (byte >> 4) if x % 2 == 0 else (byte & 15)
                r, g, b = plte[idx]
                alpha = trns[idx] if idx < len(trns) else (0 if idx == 0 else 255)
                pixels.append((r, g, b, alpha))
        elif color_type == 3:
            for x in range(width):
                idx = row[x]
                r, g, b = plte[idx]
                alpha = trns[idx] if idx < len(trns) else (0 if idx == 0 else 255)
                pixels.append((r, g, b, alpha))
        elif color_type == 2:
            for x in range(width):
                r, g, b = row[x * 3:x * 3 + 3]
                alpha = 0 if (r, g, b) == (255, 0, 255) else 255
                pixels.append((r, g, b, alpha))
        else:
            for x in range(width):
                pixels.append(tuple(row[x * 4:x * 4 + 4]))
    return width, height, pixels


def visible(pixel):
    return pixel[3] >= 128 and pixel[:3] != (255, 0, 255)


def shrink(width, height, pixels):
    cell = []
    for y in range(CELL):
        for x in range(CELL):
            sx = min(width - 1, x * width // CELL)
            sy = min(height - 1, y * height // CELL)
            cell.append(pixels[sy * width + sx])
    return cell


def quantize(cell):
    counts = {}
    for pixel in cell:
        if not visible(pixel):
            continue
        rgb = pixel[:3]
        counts[rgb] = counts.get(rgb, 0) + 1
    ranked = sorted(counts, key=lambda rgb: -counts[rgb])[:15]
    palette = [(0, 0, 0)] + ranked
    while len(palette) < 16:
        palette.append((0, 0, 0))
    indices = bytearray(CELL * CELL)
    for i, pixel in enumerate(cell):
        if not visible(pixel):
            continue
        rgb = pixel[:3]
        best_i = 1
        best_d = 1 << 30
        for color_i in range(1, 16):
            pr, pg, pb = palette[color_i]
            dist = (rgb[0] - pr) ** 2 + (rgb[1] - pg) ** 2 + (rgb[2] - pb) ** 2
            if dist < best_d:
                best_d = dist
                best_i = color_i
        indices[i] = best_i
    return indices, palette


def main():
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    lines = []
    for number, name in enumerate(ROSTER, start=1):
        src = pack_state.ROOT / "data" / "chars" / name / "000_01.png"
        width, height, pixels = read_png(src)
        indices, palette = quantize(shrink(width, height, pixels))
        symbol = f"select_mini{number}"
        pack_state.write_indexed(gfx / f"{symbol}.png", CELL, CELL, indices, palette)
        lines.append(f'SPRITE {symbol} "gfx/{symbol}.png" 2 2 NONE 0\n')
        opaque = sum(1 for value in indices if value)
        print(f"{symbol}: {opaque} opaque pixels from {name}")
    lines.append('WAV cursor "../../data/sounds/cursor.wav" PCM4\n')
    lines.append('WAV choice "../../data/sounds/choice.wav" PCM4\n')
    (pack_state.OUT_RES / "select_mini.res").write_text("".join(lines))


if __name__ == "__main__":
    main()
