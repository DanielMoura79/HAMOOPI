#!/usr/bin/env python3
"""Pack the round-win badges.

Desktop draws spr_mold_results.png and spr_result_win.png at 40x40 on the
doubled HUD. Half of that is 20x20. Best of 3 shows two badges on each side.
Index 0 of each source is transparent. The pixels use the Ryu palette on PAL2.
"""

import struct
import zlib
from pathlib import Path

import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_state

ROOT = pack_state.ROOT
MOLD = ROOT / "data" / "system" / "spr_mold_results.png"
WIN = ROOT / "data" / "system" / "spr_result_win.png"
PALETTE_PNG = ROOT / "genesis" / "res" / "gfx" / "ryu_100.png"


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def read_indexed(path):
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
    if color_type != 3 or bit_depth not in (4, 8):
        raise SystemExit(f"{path} must be 4-bit or 8-bit indexed")
    raw = zlib.decompress(idat)
    stride = (width * bit_depth + 7) // 8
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
                left = row[x - 1] if x else 0
                row[x] = (row[x] + left) & 255
        elif filt == 2:
            for x in range(stride):
                row[x] = (row[x] + prev[x]) & 255
        elif filt == 3:
            for x in range(stride):
                left = row[x - 1] if x else 0
                row[x] = (row[x] + ((left + prev[x]) // 2)) & 255
        elif filt == 4:
            for x in range(stride):
                a = row[x - 1] if x else 0
                b = prev[x]
                c = prev[x - 1] if x else 0
                row[x] = (row[x] + paeth(a, b, c)) & 255
        elif filt != 0:
            raise SystemExit(f"unsupported PNG filter {filt} in {path}")
        rows.append(row)
        prev = row
    pixels = []
    transparent = []
    for row in rows:
        for x in range(width):
            if bit_depth == 8:
                value = row[x]
            else:
                byte = row[x // 2]
                value = (byte >> 4) & 15 if x % 2 == 0 else byte & 15
            if value == 0:
                transparent.append(True)
                pixels.append((0, 0, 0))
            else:
                transparent.append(False)
                pixels.append(plte[value])
    return width, height, pixels, transparent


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


def shrink(width, height, pixels, transparent, palette):
    out_w = width // 2
    out_h = height // 2
    cell = ((out_w + 7) // 8) * 8
    cell_h = ((out_h + 7) // 8) * 8
    indices = bytearray(cell * cell_h)
    opaque = 0
    for y in range(out_h):
        for x in range(out_w):
            acc = [0, 0, 0]
            count = 0
            for oy in range(2):
                for ox in range(2):
                    src = (y * 2 + oy) * width + (x * 2 + ox)
                    if transparent[src]:
                        continue
                    count += 1
                    acc[0] += pixels[src][0]
                    acc[1] += pixels[src][1]
                    acc[2] += pixels[src][2]
            if count == 0:
                continue
            color = (acc[0] // count, acc[1] // count, acc[2] // count)
            indices[y * cell + x] = nearest(color, palette)
            opaque += 1
    return cell, cell_h, indices, opaque


def load_palette():
    data = PALETTE_PNG.read_bytes()
    pos = 8
    plte = None
    while pos < len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        tag = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b"PLTE":
            plte = [tuple(chunk[i:i + 3]) for i in range(0, len(chunk), 3)]
        elif tag == b"IEND":
            break
    if plte is None or len(plte) < 16:
        raise SystemExit("ryu_100.png has no 16-color palette")
    return plte[:16]


def pack_one(path, name, palette):
    width, height, pixels, transparent = read_indexed(path)
    cell, cell_h, indices, opaque = shrink(width, height, pixels, transparent, palette)
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    pack_state.write_indexed(gfx / f"{name}.png", cell, cell_h, indices, palette)
    print(f"{name}: {width}x{height} -> {cell}x{cell_h}, opaque {opaque}")
    return f'SPRITE {name} "gfx/{name}.png" {cell // 8} {cell_h // 8} NONE 0\n'


def pack():
    palette = load_palette()
    lines = [
        pack_one(MOLD, "pip_mold", palette),
        pack_one(WIN, "pip_win", palette),
    ]
    (pack_state.OUT_RES / "pips.res").write_text("".join(lines))


if __name__ == "__main__":
    pack()
