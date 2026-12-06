#!/usr/bin/env python3
"""Pack hit sparks 991, 992 and 993 into one sprite sheet.

The source PNGs are 4-bit indexed. The desktop centers each image on the hit
with XAlign = YAlign = -width/2. Palette 0 already holds the bars and the
font, so spark colors start at index 3. A color that appears once takes the
nearest kept color: the union is 13 and only 12 slots are free.
"""

import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SYSTEM = ROOT / "data" / "system"
OUT_RES = ROOT / "genesis" / "res"
OUT_INC = ROOT / "genesis" / "inc"
STATES = (991, 992, 993)
COLOR_BASE = 3
COLOR_LIMIT = 12


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def load_indexed(path):
    data = Path(path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit(f"{path} is not a PNG")
    pos = 8
    width = height = bit_depth = color_type = None
    idat = b""
    plte = None
    trns = b""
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
    if color_type != 3:
        raise SystemExit(f"{path} must be indexed")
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
                row[x] = (row[x] + (row[x - 1] if x >= 1 else 0)) & 255
        elif filt == 2:
            for x in range(stride):
                row[x] = (row[x] + prev[x]) & 255
        elif filt == 3:
            for x in range(stride):
                left = row[x - 1] if x >= 1 else 0
                row[x] = (row[x] + ((left + prev[x]) // 2)) & 255
        elif filt == 4:
            for x in range(stride):
                a = row[x - 1] if x >= 1 else 0
                b = prev[x]
                c = prev[x - 1] if x >= 1 else 0
                row[x] = (row[x] + paeth(a, b, c)) & 255
        elif filt != 0:
            raise SystemExit(f"unsupported PNG filter {filt} in {path}")
        rows.append(row)
        prev = row
    pixels = []
    for row in rows:
        if bit_depth == 8:
            pixels.extend(row[:width])
        elif bit_depth == 4:
            for x in range(width):
                byte = row[x // 2]
                pixels.append((byte >> 4) & 15 if x % 2 == 0 else byte & 15)
        elif bit_depth == 2:
            for x in range(width):
                byte = row[x // 4]
                pixels.append((byte >> (6 - (x % 4) * 2)) & 3)
        elif bit_depth == 1:
            for x in range(width):
                byte = row[x // 8]
                pixels.append((byte >> (7 - (x % 8))) & 1)
        else:
            raise SystemExit(f"{path} bit depth {bit_depth} is not supported")
    transparent = {i for i, alpha in enumerate(trns) if alpha == 0}
    transparent.add(0)
    return width, height, plte, pixels, transparent


def write_indexed(path, width, height, indices, palette):
    raw = bytearray()
    for y in range(height):
        raw.append(0)
        raw.extend(indices[y * width:(y + 1) * width])
    def chunk(tag, payload):
        return struct.pack(">I", len(payload)) + tag + payload + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF)
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 3, 0, 0, 0)
    plte = b"".join(bytes(color) for color in palette)
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", ihdr)
    png += chunk(b"PLTE", plte)
    png += chunk(b"tRNS", bytes([0]))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 9))
    png += chunk(b"IEND", b"")
    path.write_bytes(png)


def nearest(color, kept):
    cr, cg, cb = color
    best = kept[0]
    best_dist = None
    for other in kept:
        or_, og, ob = other
        dist = (cr - or_) ** 2 + (cg - og) ** 2 + (cb - ob) ** 2
        if best_dist is None or dist < best_dist:
            best = other
            best_dist = dist
    return best


def load_states():
    states = []
    counts = {}
    order = []
    for state in STATES:
        frames = []
        for frame_i in range(6):
            path = SYSTEM / f"{state}_{frame_i:02d}.png"
            width, height, plte, pixels, transparent = load_indexed(path)
            rgb = []
            for index in pixels:
                if index in transparent:
                    rgb.append(None)
                    continue
                color = plte[index]
                rgb.append(color)
                if color not in counts:
                    order.append(color)
                    counts[color] = 0
                counts[color] += 1
            frames.append((width, height, rgb))
        states.append({"state": state, "frames": frames})
    kept = [color for color in order if counts[color] > 1]
    while len(kept) > COLOR_LIMIT:
        rare = min(kept, key=lambda color: counts[color])
        kept.remove(rare)
    mapping = {}
    for color in order:
        if color in kept:
            mapping[color] = color
        else:
            mapping[color] = nearest(color, kept)
            print(f"pixel {color[0]:02x}{color[1]:02x}{color[2]:02x} -> "
                  f"{mapping[color][0]:02x}{mapping[color][1]:02x}{mapping[color][2]:02x}")
    if len(kept) > COLOR_LIMIT:
        raise SystemExit(f"sparks use {len(kept)} colors; palette 0 has {COLOR_LIMIT} free")
    return states, kept, mapping


def cell_for(state):
    width, height, _rgb = state["frames"][0]
    center_x = width // 2
    center_y = height // 2
    min_x = width
    min_y = height
    max_x = 0
    max_y = 0
    for _w, _h, rgb in state["frames"]:
        for y in range(height):
            for x in range(width):
                if rgb[y * width + x] is None:
                    continue
                min_x = min(min_x, x)
                min_y = min(min_y, y)
                max_x = max(max_x, x)
                max_y = max(max_y, y)
    anchor_x = center_x - min_x
    anchor_y = center_y - min_y
    cell_w = ((max_x - min_x + 8) // 8) * 8
    cell_h = ((max_y - min_y + 8) // 8) * 8
    return center_x, center_y, anchor_x, anchor_y, cell_w, cell_h


def paint(state, cell, color_index, mapping):
    center_x, center_y, anchor_x, anchor_y, cell_w, cell_h = cell
    frames = state["frames"]
    width, height, _rgb = frames[0]
    sheet_w = cell_w * len(frames)
    sheet = bytearray(sheet_w * cell_h)
    for frame_i, (_w, _h, rgb) in enumerate(frames):
        base_x = frame_i * cell_w
        for y in range(height):
            for x in range(width):
                color = rgb[y * width + x]
                if color is None:
                    continue
                dx = base_x + anchor_x + (x - center_x)
                dy = anchor_y + (y - center_y)
                sheet[dy * sheet_w + dx] = color_index[mapping[color]]
    return sheet_w, sheet


def pack():
    states, kept, mapping = load_states()
    palette = [(0, 0, 0), (0xC0, 0x20, 0x20), (0xF0, 0xD0, 0x40)]
    palette.extend(kept)
    while len(palette) < 16:
        palette.append((0, 0, 0))
    color_index = {color: COLOR_BASE + i for i, color in enumerate(kept)}
    gfx = OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    OUT_INC.mkdir(parents=True, exist_ok=True)
    res_lines = []
    anchors = []
    for state in states:
        cell = cell_for(state)
        _cx, _cy, anchor_x, anchor_y, cell_w, cell_h = cell
        sheet_w, sheet = paint(state, cell, color_index, mapping)
        name = f"spark_{state['state']}"
        write_indexed(gfx / f"{name}.png", sheet_w, cell_h, sheet, palette)
        res_lines.append(f'SPRITE {name} "gfx/{name}.png" {cell_w // 8} {cell_h // 8} NONE 0\n')
        anchors.append((state["state"], anchor_x, anchor_y))
        columns = (cell_w + 31) // 32
        rows = (cell_h + 31) // 32
        print(f"{name}: {cell_w}x{cell_h}, anchor {anchor_x},{anchor_y}, grid {columns * rows}")
    (OUT_RES / "spark.res").write_text("".join(res_lines))
    rgb_lines = ", ".join(f"0x{r:02X}{g:02X}{b:02X}" for r, g, b in kept)
    (OUT_INC / "spark_pal.h").write_text(
        "#ifndef SPARK_PAL_H\n"
        "#define SPARK_PAL_H\n"
        "\n"
        "/* Palette 0 slots 0, 1, 2 and 15 stay transparent, the bars, and the font. */\n"
        f"#define SPARK_COLOR_BASE {COLOR_BASE}\n"
        f"static const u32 spark_rgb[] = {{ {rgb_lines} }};\n"
        "#define SPARK_RGB_COUNT (sizeof spark_rgb / sizeof spark_rgb[0])\n"
        "\n"
        "#endif\n"
    )
    anchor_lines = []
    for state, anchor_x, anchor_y in anchors:
        anchor_lines.append(f"#define SPARK_{state}_AX {anchor_x}\n")
        anchor_lines.append(f"#define SPARK_{state}_AY {anchor_y}\n")
    (OUT_INC / "spark_anim.h").write_text(
        "#ifndef SPARK_ANIM_H\n"
        "#define SPARK_ANIM_H\n"
        "\n"
        + "".join(anchor_lines)
        + "\n#endif\n"
    )
    print(f"spark colors {len(kept)}")


if __name__ == "__main__":
    pack()
