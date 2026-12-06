#!/usr/bin/env python3
"""Pack framed 16x16 Ryu portraits using the shared fight palette."""

import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_state

ROOT = pack_state.ROOT
CHARS = ROOT / "data" / "chars"
PALETTE_PNG = ROOT / "genesis" / "res" / "gfx" / "ryu_100.png"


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
        elif tag == b"IDAT":
            idat += chunk
        elif tag == b"IEND":
            break
    if bit_depth != 8 or color_type not in (2, 3, 6):
        raise SystemExit(f"{path} must be 8-bit RGB, indexed, or RGBA")
    raw = zlib.decompress(idat)
    if color_type == 3:
        channels = 1
    elif color_type == 2:
        channels = 3
    else:
        channels = 4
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
                row[x] = (row[x] + (row[x - channels] if x >= channels else 0)) & 255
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
        for x in range(width):
            if color_type == 3:
                pixels.append(plte[row[x]])
            elif color_type == 2:
                i = x * 3
                pixels.append((row[i], row[i + 1], row[i + 2]))
            else:
                i = x * 4
                pixels.append((row[i], row[i + 1], row[i + 2]))
    return width, height, pixels, plte


def nearest(color, palette):
    best_i = 1
    best_d = None
    for i in range(1, len(palette)):
        pr, pg, pb = palette[i]
        dr = color[0] - pr
        dg = color[1] - pg
        db = color[2] - pb
        dist = dr * dr + dg * dg + db * db
        if best_d is None or dist < best_d:
            best_d = dist
            best_i = i
    return best_i


def pack():
    _pw, _ph, _pp, palette = read_png(PALETTE_PNG)
    if palette is None or len(palette) < 16:
        raise SystemExit("ryu_100.png has no 16-color palette")
    palette = palette[:16]
    cell = 16
    edge = nearest((180, 162, 132), palette)
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    lines = []
    for name, folder in (("portrait", "RyuSSF2T"), ("portrait_hd", "RyuHD")):
        width, height, pixels, _plte = read_png(CHARS / folder / "000_01.png")
        indices = bytearray([edge]) * (cell * cell)
        inner = cell - 2
        # Average each source area inside the inset, keeping the bezel visible.
        for y in range(inner):
            y0, y1 = y * height // inner, (y + 1) * height // inner
            for x in range(inner):
                x0, x1 = x * width // inner, (x + 1) * width // inner
                area = [pixels[sy * width + sx] for sy in range(y0, y1) for sx in range(x0, x1)]
                color = tuple(sum(channel) // len(area) for channel in zip(*area))
                indices[(y + 1) * cell + x + 1] = nearest(color, palette)
        pack_state.write_indexed(gfx / f"{name}.png", cell, cell, indices, palette)
        lines.append(f'SPRITE {name} "gfx/{name}.png" 2 2 NONE 0\n')
    (pack_state.OUT_RES / "portrait.res").write_text("".join(lines))


if __name__ == "__main__":
    pack()
