#!/usr/bin/env python3
"""Pack one character state into an SGDK sprite sheet.

Reads data/chars/<name>/<state>_*.png and the matching char.ini section.
Writes a 16-color sheet (index 0 transparent), the .res entry, and a small
header with the frame times and the pivot.
"""

import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CHARS = ROOT / "data" / "chars"
OUT_RES = ROOT / "genesis" / "res"
OUT_INC = ROOT / "genesis" / "inc"


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def load_rgba(path):
    data = Path(path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit(f"{path} is not a PNG")
    pos = 8
    width = height = bit_depth = color_type = None
    idat = b""
    while pos < len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        tag = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b"IHDR":
            width, height, bit_depth, color_type = struct.unpack(">IIBB", chunk[:10])
        elif tag == b"IDAT":
            idat += chunk
        elif tag == b"IEND":
            break
    if color_type != 6 or bit_depth != 8:
        raise SystemExit(f"{path} must be 8-bit RGBA")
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
    return width, height, rows


def opaque(pixel):
    r, g, b, a = pixel
    if a < 16:
        return False
    if r > 250 and g < 8 and b > 250:
        return False
    return True


def parse_section(path, state):
    section = None
    values = {}
    for line in Path(path).read_text(errors="replace").splitlines():
        line = line.split(";", 1)[0].strip()
        if not line:
            continue
        if line.startswith("[") and line.endswith("]"):
            if section == state:
                break
            section = line[1:-1]
            continue
        if section == state and "=" in line:
            key, value = line.split("=", 1)
            values[key.strip()] = value.strip()
    if "XAlign" not in values or "YAlign" not in values:
        raise SystemExit(f"{path} has no [{state}] align")
    return values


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


def pack(char_name, state):
    folder = CHARS / char_name
    ini = parse_section(folder / "char.ini", state)
    x_align = int(ini["XAlign"])
    y_align = int(ini["YAlign"])
    frames = []
    colors = []
    seen = set()
    index = 0
    while True:
        path = folder / f"{state}_{index:02d}.png"
        if not path.exists():
            break
        width, height, rows = load_rgba(path)
        pixels = []
        for row in rows:
            for x in range(width):
                pixel = tuple(row[x * 4:x * 4 + 4])
                if opaque(pixel):
                    rgb = pixel[:3]
                    if rgb not in seen:
                        seen.add(rgb)
                        colors.append(rgb)
                pixels.append(pixel)
        frames.append((width, height, pixels))
        index += 1
    if not frames:
        raise SystemExit(f"no frames for {char_name} state {state}")
    if len(colors) > 15:
        raise SystemExit(f"{char_name} state {state} uses {len(colors)} colors; the Genesis palette holds 15")
    palette = [(0, 0, 0)] + colors
    while len(palette) < 16:
        palette.append((0, 0, 0))
    color_index = {rgb: i + 1 for i, rgb in enumerate(colors)}

    max_left = max_right = max_up = max_down = 0
    for width, height, _pixels in frames:
        max_left = max(max_left, x_align)
        max_right = max(max_right, width - x_align)
        max_up = max(max_up, y_align)
        max_down = max(max_down, height - y_align)
    cell_w = ((max_left + max_right + 7) // 8) * 8
    cell_h = ((max_up + max_down + 7) // 8) * 8
    anchor_x = max_left
    anchor_y = max_up

    sheet_w = cell_w * len(frames)
    sheet = bytearray(sheet_w * cell_h)
    for frame_i, (width, height, pixels) in enumerate(frames):
        origin_x = anchor_x - x_align
        origin_y = anchor_y - y_align
        base_x = frame_i * cell_w
        for y in range(height):
            for x in range(width):
                pixel = pixels[y * width + x]
                if not opaque(pixel):
                    continue
                dx = base_x + origin_x + x
                dy = origin_y + y
                sheet[dy * sheet_w + dx] = color_index[pixel[:3]]

    gfx = OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    OUT_INC.mkdir(parents=True, exist_ok=True)
    sheet_name = f"ryu_{state}.png"
    write_indexed(gfx / sheet_name, sheet_w, cell_h, sheet, palette)

    tiles_w = cell_w // 8
    tiles_h = cell_h // 8
    (OUT_RES / "ryu.res").write_text(
        f'SPRITE ryu_idle "gfx/{sheet_name}" {tiles_w} {tiles_h} NONE\n'
    )

    times = []
    for frame_i in range(len(frames)):
        key = f"FrameTime_{frame_i:02d}"
        times.append(int(ini.get(key, "4")))
    time_list = ", ".join(str(value) for value in times)
    symbol = f"ryu_{state}"
    (OUT_INC / f"{symbol}.h").write_text(
        f"#ifndef {symbol.upper()}_H\n"
        f"#define {symbol.upper()}_H\n"
        f"#define {symbol.upper()}_FRAMES {len(frames)}\n"
        f"#define {symbol.upper()}_CELL_W {cell_w}\n"
        f"#define {symbol.upper()}_CELL_H {cell_h}\n"
        f"#define {symbol.upper()}_ANCHOR_X {anchor_x}\n"
        f"#define {symbol.upper()}_ANCHOR_Y {anchor_y}\n"
        f"static const unsigned char {symbol}_time[{symbol.upper()}_FRAMES] = {{ {time_list} }};\n"
        f"#endif\n"
    )
    print(f"{char_name} {state}: {len(frames)} frames, {cell_w}x{cell_h}, {len(colors)} colors")


if __name__ == "__main__":
    character = sys.argv[1] if len(sys.argv) > 1 else "RyuSSF2T"
    state = sys.argv[2] if len(sys.argv) > 2 else "100"
    pack(character, state)
