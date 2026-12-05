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


def tenth(text):
    if text is None or text == "":
        return 0
    return int(round(float(text) * 10))


def load_state(folder, state):
    ini = parse_section(folder / "char.ini", state)
    frames = []
    index = 0
    while True:
        path = folder / f"{state}_{index:02d}.png"
        if not path.exists():
            break
        width, height, rows = load_rgba(path)
        pixels = []
        for row in rows:
            for x in range(width):
                pixels.append(tuple(row[x * 4:x * 4 + 4]))
        frames.append((width, height, pixels))
        index += 1
    if not frames:
        raise SystemExit(f"no frames for state {state}")
    times = []
    for frame_i in range(len(frames)):
        times.append(int(ini.get(f"FrameTime_{frame_i:02d}", "4")))
    return {
        "state": state,
        "ini": ini,
        "frames": frames,
        "times": times,
        "x_align": int(ini["XAlign"]),
        "y_align": int(ini["YAlign"]),
        "hspeed": int(float(ini.get("Hspeed", "0"))),
        "vspeed_tenth": tenth(ini.get("Vspeed")),
        "gravity_tenth": tenth(ini.get("Gravity")),
    }


def cell_box(state):
    max_left = max_right = max_up = max_down = 0
    x_align = state["x_align"]
    y_align = state["y_align"]
    for width, height, _pixels in state["frames"]:
        max_left = max(max_left, x_align)
        max_right = max(max_right, width - x_align)
        max_up = max(max_up, y_align)
        max_down = max(max_down, height - y_align)
    return {
        "cell_w": ((max_left + max_right + 7) // 8) * 8,
        "cell_h": ((max_up + max_down + 7) // 8) * 8,
        "anchor_x": max_left,
        "anchor_y": max_up,
    }


def paint(state, box, color_index):
    cell_w = box["cell_w"]
    cell_h = box["cell_h"]
    sheet_w = cell_w * len(state["frames"])
    sheet = bytearray(sheet_w * cell_h)
    origin_x = box["anchor_x"] - state["x_align"]
    origin_y = box["anchor_y"] - state["y_align"]
    for frame_i, (width, height, pixels) in enumerate(state["frames"]):
        base_x = frame_i * cell_w
        for y in range(height):
            for x in range(width):
                pixel = pixels[y * width + x]
                if not opaque(pixel):
                    continue
                dx = base_x + origin_x + x
                dy = origin_y + y
                sheet[dy * sheet_w + dx] = color_index[pixel[:3]]
    return sheet_w, sheet


def parse_chbox(path):
    sections = {}
    current = None
    if not path.exists():
        return sections
    for line in path.read_text(errors="replace").splitlines():
        line = line.split(";", 1)[0].strip()
        if not line:
            continue
        if line.startswith("[") and line.endswith("]"):
            current = line[1:-1]
            sections[current] = {}
            continue
        if current and "=" in line:
            key, value = line.split("=", 1)
            sections[current][key.strip()] = int(float(value.strip()))
    return sections


def box_fields(section, prefix):
    keys = [prefix + "x1", prefix + "y1", prefix + "x2", prefix + "y2"]
    if not all(key in section for key in keys):
        return None
    return [section[key] for key in keys]


def write_boxes(folder, loaded):
    sections = parse_chbox(folder / "chbox.ini")
    rows = []
    for state in loaded:
        for frame_i in range(len(state["frames"])):
            section = sections.get(f"{state['state']}_{frame_i:02d}", {})
            hit = box_fields(section, "HitBox01")
            hurt = box_fields(section, "HurtBox01")
            hit_vals = hit if hit else [0, 0, 0, 0]
            hurt_vals = hurt if hurt else [0, 0, 0, 0]
            rows.append(
                "    {{ {state}, {frame}, {hit_on}, {hurt_on}, {hx1}, {hy1}, {hx2}, {hy2}, {ux1}, {uy1}, {ux2}, {uy2} }},\n".format(
                    state=state["state"],
                    frame=frame_i,
                    hit_on=1 if hit else 0,
                    hurt_on=1 if hurt else 0,
                    hx1=hit_vals[0], hy1=hit_vals[1], hx2=hit_vals[2], hy2=hit_vals[3],
                    ux1=hurt_vals[0], uy1=hurt_vals[1], ux2=hurt_vals[2], uy2=hurt_vals[3],
                )
            )
    (OUT_INC / "ryu_boxes.h").write_text(
        "#ifndef RYU_BOXES_H\n"
        "#define RYU_BOXES_H\n"
        "\n"
        "#include <genesis.h>\n"
        "\n"
        "typedef struct {\n"
        "    u16 state;\n"
        "    u8 frame;\n"
        "    u8 hit_on;\n"
        "    u8 hurt_on;\n"
        "    s16 hx1;\n"
        "    s16 hy1;\n"
        "    s16 hx2;\n"
        "    s16 hy2;\n"
        "    s16 ux1;\n"
        "    s16 uy1;\n"
        "    s16 ux2;\n"
        "    s16 uy2;\n"
        "} RyuBox;\n"
        "\n"
        "const RyuBox *ryu_box(u16 state, u8 frame);\n"
        "\n"
        "#endif\n"
    )
    (ROOT / "genesis" / "src" / "ryu_boxes.c").write_text(
        "#include \"ryu_boxes.h\"\n"
        "\n"
        "static const RyuBox ryu_boxes[] = {\n"
        + "".join(rows)
        + "};\n"
        "\n"
        "const RyuBox *ryu_box(u16 state, u8 frame) {\n"
        "    u16 i;\n"
        "    u16 count = sizeof ryu_boxes / sizeof ryu_boxes[0];\n"
        "    for (i = 0; i < count; i++) {\n"
        "        if (ryu_boxes[i].state == state && ryu_boxes[i].frame == frame) {\n"
        "            return &ryu_boxes[i];\n"
        "        }\n"
        "    }\n"
        "    return 0;\n"
        "}\n"
    )


def own_palette(state):
    colors = []
    seen = set()
    for _width, _height, pixels in state["frames"]:
        for pixel in pixels:
            if not opaque(pixel):
                continue
            rgb = pixel[:3]
            if rgb not in seen:
                seen.add(rgb)
                colors.append(rgb)
    if len(colors) > 15:
        raise SystemExit(f"state {state['state']} uses {len(colors)} colors; the Genesis palette holds 15")
    palette = [(0, 0, 0)] + colors
    while len(palette) < 16:
        palette.append((0, 0, 0))
    return palette, {rgb: i + 1 for i, rgb in enumerate(colors)}


def pack(char_name, states):
    folder = CHARS / char_name
    own = set()
    names = []
    for token in states:
        if token.startswith("own:"):
            name = token.split(":", 1)[1]
            own.add(name)
            names.append(name)
        else:
            names.append(token)
    loaded = [load_state(folder, state) for state in names]
    colors = []
    seen = set()
    for state in loaded:
        if state["state"] in own:
            continue
        for _width, _height, pixels in state["frames"]:
            for pixel in pixels:
                if not opaque(pixel):
                    continue
                rgb = pixel[:3]
                if rgb not in seen:
                    seen.add(rgb)
                    colors.append(rgb)
    if len(colors) > 15:
        raise SystemExit(f"{char_name} uses {len(colors)} colors; the Genesis palette holds 15")
    palette = [(0, 0, 0)] + colors
    while len(palette) < 16:
        palette.append((0, 0, 0))
    color_index = {rgb: i + 1 for i, rgb in enumerate(colors)}

    gfx = OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    OUT_INC.mkdir(parents=True, exist_ok=True)
    (ROOT / "genesis" / "src").mkdir(parents=True, exist_ok=True)

    res_lines = []
    time_lines = []
    table_lines = []
    for state in loaded:
        box = cell_box(state)
        sheet_palette = palette
        sheet_index = color_index
        if state["state"] in own:
            sheet_palette, sheet_index = own_palette(state)
        sheet_w, sheet = paint(state, box, sheet_index)
        name = f"ryu_{state['state']}"
        write_indexed(gfx / f"{name}.png", sheet_w, box["cell_h"], sheet, sheet_palette)
        tiles_w = box["cell_w"] // 8
        tiles_h = box["cell_h"] // 8
        res_lines.append(f'SPRITE {name} "gfx/{name}.png" {tiles_w} {tiles_h} NONE 0\n')
        time_list = ", ".join(str(value) for value in state["times"])
        time_lines.append(f"static const u8 {name}_time[] = {{ {time_list} }};\n")
        table_lines.append(
            "    {{ {state}, {frames}, {anchor_x}, {anchor_y}, {cell_w}, {hspeed}, {vspeed}, {gravity}, {name}_time, &{name} }},\n".format(
                state=state["state"],
                frames=len(state["frames"]),
                anchor_x=box["anchor_x"],
                anchor_y=box["anchor_y"],
                cell_w=box["cell_w"],
                hspeed=state["hspeed"],
                vspeed=state["vspeed_tenth"],
                gravity=state["gravity_tenth"],
                name=name,
            )
        )
        print(f"{char_name} {state['state']}: {len(state['frames'])} frames, {box['cell_w']}x{box['cell_h']}, {len(sheet_index)} colors")

    (OUT_RES / "ryu.res").write_text("".join(res_lines))
    stale = OUT_INC / "ryu_100.h"
    if stale.exists():
        stale.unlink()
    (OUT_INC / "ryu_moves.h").write_text(
        "#ifndef RYU_MOVES_H\n"
        "#define RYU_MOVES_H\n"
        "\n"
        "#include <genesis.h>\n"
        "\n"
        "typedef struct {\n"
        "    u16 state;\n"
        "    u8 frames;\n"
        "    u16 anchor_x;\n"
        "    u16 anchor_y;\n"
        "    u16 cell_w;\n"
        "    s16 hspeed;\n"
        "    s16 vspeed_tenth;\n"
        "    u16 gravity_tenth;\n"
        "    const u8 *time;\n"
        "    const SpriteDefinition *sprite;\n"
        "} RyuMove;\n"
        "\n"
        "extern const RyuMove ryu_moves[];\n"
        "extern const u16 ryu_move_count;\n"
        "\n"
        "#endif\n"
    )
    (ROOT / "genesis" / "src" / "ryu_moves.c").write_text(
        "#include \"ryu_moves.h\"\n"
        "#include \"ryu.h\"\n"
        "\n"
        + "".join(time_lines)
        + "\nconst RyuMove ryu_moves[] = {\n"
        + "".join(table_lines)
        + "};\n"
        "const u16 ryu_move_count = sizeof ryu_moves / sizeof ryu_moves[0];\n"
    )
    write_boxes(folder, loaded)


if __name__ == "__main__":
    character = sys.argv[1] if len(sys.argv) > 1 else "RyuSSF2T"
    states = sys.argv[2:] if len(sys.argv) > 2 else ["100"]
    pack(character, states)
