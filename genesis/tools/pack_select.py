#!/usr/bin/env python3
"""Convert the desktop selection art to 320x224 and four Genesis palettes."""

import struct
import sys
import zlib
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_state

ROSTER = ("CharTemplate", "RyuHD", "RyuSSF2T")
UI_PALETTE = [
    (0, 0, 0), (15, 13, 13), (36, 36, 36), (72, 54, 45),
    (112, 36, 14), (180, 54, 0), (252, 72, 0), (252, 145, 72),
    (22, 54, 110), (60, 108, 195), (142, 201, 129), (218, 218, 169),
    (0, 144, 252), (252, 0, 36), (164, 164, 164), (255, 255, 255),
]
VS_BACKDROP_PALETTE = [
    (0, 0, 0), (0, 0, 0), (36, 36, 36), (72, 72, 72),
    (36, 0, 0), (72, 36, 36), (108, 36, 0), (144, 36, 0),
    (180, 36, 0), (216, 36, 0), (252, 36, 0), (252, 72, 0),
    (252, 108, 0), (252, 144, 36), (252, 180, 72), (252, 216, 144),
]
VS_EMBLEM_PALETTE = [
    (0, 0, 0), (0, 0, 0), (36, 0, 0), (72, 0, 0),
    (108, 0, 0), (144, 0, 0), (180, 0, 0), (216, 0, 0),
    (252, 36, 0), (252, 72, 0), (252, 108, 0), (252, 144, 36),
    (252, 180, 72), (252, 216, 108), (252, 252, 180), (255, 255, 255),
]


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
    if not ((color_type == 3 and bit_depth in (1, 2, 4, 8))
            or (color_type in (0, 2, 6) and bit_depth == 8)):
        raise SystemExit(f"unsupported PNG color type or depth in {path}")
    raw = zlib.decompress(idat)
    if color_type == 3:
        channels = 1
        stride = (width * bit_depth + 7) // 8
    elif color_type == 2:
        channels = 3
        stride = width * 3
    elif color_type == 6:
        channels = 4
        stride = width * 4
    else:
        channels = 1
        stride = width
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
        if color_type == 3:
            mask = (1 << bit_depth) - 1
            for x in range(width):
                bit = x * bit_depth
                idx = (row[bit // 8] >> (8 - bit_depth - bit % 8)) & mask
                r, g, b = plte[idx]
                alpha = trns[idx] if idx < len(trns) else 255
                pixels.append((r, g, b, alpha))
        elif color_type == 2:
            for x in range(width):
                r, g, b = row[x * 3:x * 3 + 3]
                alpha = 0 if (r, g, b) == (255, 0, 255) else 255
                pixels.append((r, g, b, alpha))
        elif color_type == 6:
            for x in range(width):
                pixels.append(tuple(row[x * 4:x * 4 + 4]))
        else:
            transparent = int.from_bytes(trns, "big") if trns else None
            pixels.extend((gray, gray, gray, 0 if gray == transparent else 255) for gray in row)
    return width, height, pixels


def visible(pixel):
    return pixel[3] >= 128 and pixel[:3] != (255, 0, 255)


def resize(path, out_w, out_h):
    width, height, pixels = read_png(path)
    return [pixels[(y * height // out_h) * width + x * width // out_w]
            for y in range(out_h) for x in range(out_w)]


def genesis_color(rgb):
    return tuple(round(value * 7 / 255) * 36 for value in rgb)


def character_palette(pixels):
    counts = Counter(genesis_color(pixel[:3]) for pixel in pixels if visible(pixel))
    groups = [list(counts)]
    while len(groups) < 15:
        group = max(groups, key=lambda colors: sum(counts[c] for c in colors) if len(colors) > 1 else 0)
        if len(group) < 2:
            break
        channel = max(range(3), key=lambda i: max(c[i] for c in group) - min(c[i] for c in group))
        group.sort(key=lambda c: c[channel])
        half = sum(counts[c] for c in group) / 2
        total = 0
        for split, color in enumerate(group[:-1], start=1):
            total += counts[color]
            if total >= half:
                break
        groups.remove(group)
        groups.extend((group[:split], group[split:]))

    palette = [(0, 0, 0)] + [max(colors, key=counts.get) for colors in groups if colors]
    return palette + [(0, 0, 0)] * (16 - len(palette))


def write_art(gfx, symbol, width, height, pixels, palette):
    colors = {pixel[:3] for pixel in pixels if visible(pixel)}
    match = {rgb: min(range(1, len(palette)),
                     key=lambda i: sum((a - b) ** 2 for a, b in zip(rgb, palette[i])))
             for rgb in colors}
    indices = bytearray(match[pixel[:3]] if visible(pixel) else 0 for pixel in pixels)
    pack_state.write_indexed(gfx / f"{symbol}.png", width, height, indices, palette)


def write_versus(gfx, system):
    backdrop = resize(system / "VS_SCREEN.png", 320, 224)
    write_art(gfx, "versus_backdrop", 320, 224, backdrop, VS_BACKDROP_PALETTE)

    # The desktop places the 250x200 emblem at (195, 20) on its 640x480 screen.
    # Pad its scaled image to 128x96 so the plane can draw it at (96, 8).
    emblem = resize(system / "vs_icon.png", 125, 93)
    emblem_cell = [(0, 0, 0, 0)] * (128 * 96)
    for y in range(93):
        start = (y + 1) * 128 + 2
        emblem_cell[start:start + 125] = emblem[y * 125:(y + 1) * 125]
    write_art(gfx, "versus_emblem", 128, 96, emblem_cell, VS_EMBLEM_PALETTE)


def main():
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    lines = []
    system = pack_state.ROOT / "data" / "system"
    for kind, symbol, filename, width, height in (
        ("IMAGE", "select_backdrop", "SELECT_CHARS.png", 320, 224),
        ("IMAGE", "select_slot", "spr_cursor_vazio.png", 32, 32),
        ("IMAGE", "select_stage_banner", "SELECT_BG.png", 304, 32),
        ("SPRITE", "select_cursor_a", "spr_p1_cursor.png", 32, 32),
        ("SPRITE", "select_cursor_b", "spr_p2_cursor.png", 32, 32),
        ("SPRITE", "select_mark_a", "sel_mark_p1.png", 16, 8),
        ("SPRITE", "select_mark_b", "sel_mark_p2.png", 16, 8),
        ("SPRITE", "select_map_marker", "spr_ponteiro.png", 16, 16),
    ):
        write_art(gfx, symbol, width, height, resize(system / filename, width, height), UI_PALETTE)
        cell = f" {width // 8} {height // 8}" if kind == "SPRITE" else ""
        timer = " 0" if kind == "SPRITE" else ""
        lines.append(f'{kind} {symbol} "gfx/{symbol}.png"{cell} NONE{timer}\n')

    write_versus(gfx, system)
    lines.extend((
        'IMAGE versus_backdrop "gfx/versus_backdrop.png" NONE\n',
        'IMAGE versus_emblem "gfx/versus_emblem.png" NONE\n',
    ))

    for number, name in enumerate(ROSTER, start=1):
        folder = pack_state.CHARS / name
        mini = resize(folder / "000_01.png", 32, 32)
        palette_sample = [mini[y * 32 + x] for y in range(0, 32, 2) for x in range(0, 32, 2)]
        portrait = resize(folder / "000_00.png", 128, 120)
        palette = character_palette(portrait + palette_sample * 8)
        for label, width, height, pixels in (("mini", 32, 32, mini), ("portrait", 128, 120, portrait)):
            symbol = f"select_{label}{number}"
            write_art(gfx, symbol, width, height, pixels, palette)
            lines.append(f'SPRITE {symbol} "gfx/{symbol}.png" {width // 8} {height // 8} NONE 0\n')

    lines.append('WAV cursor "../../data/sounds/cursor.wav" PCM4\n')
    lines.append('WAV choice "../../data/sounds/choice.wav" PCM4\n')
    (pack_state.OUT_RES / "select_mini.res").write_text("".join(lines))


if __name__ == "__main__":
    main()
