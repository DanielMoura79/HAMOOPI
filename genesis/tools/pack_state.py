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


def load_frame(path):
    """RGBA, RGB, or indexed PNG. Index 0 is transparent when tRNS is absent."""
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
    if color_type not in (2, 3, 6) or bit_depth not in (1, 2, 4, 8):
        raise SystemExit(f"{path} is an unsupported PNG ({bit_depth}-bit type {color_type})")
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
    if color_type == 3:
        for row in rows:
            for x in range(width):
                if bit_depth == 8:
                    idx = row[x]
                elif bit_depth == 4:
                    byte = row[x // 2]
                    idx = (byte >> 4) if x % 2 == 0 else (byte & 15)
                elif bit_depth == 2:
                    byte = row[x // 4]
                    idx = (byte >> (6 - 2 * (x % 4))) & 3
                else:
                    byte = row[x // 8]
                    idx = (byte >> (7 - (x % 8))) & 1
                alpha = trns[idx] if idx < len(trns) else (0 if idx == 0 else 255)
                r, g, b = plte[idx]
                pixels.append((r, g, b, alpha))
    elif color_type == 2:
        for row in rows:
            for x in range(width):
                r, g, b = row[x * 3:x * 3 + 3]
                alpha = 0 if (r, g, b) == (255, 0, 255) else 255
                pixels.append((r, g, b, alpha))
    else:
        for row in rows:
            for x in range(width):
                pixels.append(tuple(row[x * 4:x * 4 + 4]))
    return width, height, pixels


def load_state(folder, state):
    if folder.name == "RyuSSF2T" and state == "710":
        return load_ryu_tatsumaki(folder)
    ini = parse_section(folder / "char.ini", state)
    frames = []
    index = 0
    while True:
        path = folder / f"{state}_{index:02d}.png"
        if not path.exists():
            break
        width, height, pixels = load_frame(path)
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


def load_ryu_tatsumaki(folder):
    # Assemble a spin from Ryu's existing crouch, airborne and roundhouse poses.
    # Each entry is a source frame, a horizontal mirror, and a vertical offset.
    startup = [
        ("200_00", False, 0), ("306_05", False, 0), ("306_04", False, 0),
        ("306_03", False, 0), ("306_01", True, 0),
    ]
    spin = [
        ("306_02", True, 0), ("306_03", True, 0),
        ("156_03", False, 12), ("306_05", False, 0),
    ]
    recovery = [("326_00", False, 0), ("156_04", False, 0)]
    sequence = startup + spin * 3 + recovery
    poses = []
    sections = parse_chbox(folder / "chbox.ini")
    for name, flip, dy in sequence:
        source = parse_section(folder / "char.ini", name.split("_")[0])
        width, height, pixels = load_frame(folder / f"{name}.png")
        x = int(source["XAlign"])
        y = int(source["YAlign"]) - dy
        if flip:
            x = width - x
        poses.append((width, height, pixels, x, y))
    anchor_x = max(x for _, _, _, x, _ in poses)
    anchor_y = max(y for _, _, _, _, y in poses)
    cell_w = anchor_x + max(w - x for w, _, _, x, _ in poses)
    cell_h = anchor_y + max(h - y for _, h, _, _, y in poses)

    frames = []
    boxes = []
    for (name, flip, dy), (width, height, pixels, x, y) in zip(sequence, poses):
        cell = [(0, 0, 0, 0)] * (cell_w * cell_h)
        for row in range(height):
            line = pixels[row * width:(row + 1) * width]
            dest = (anchor_y - y + row) * cell_w + anchor_x - x
            cell[dest:dest + width] = line[::-1] if flip else line
        frames.append((cell_w, cell_h, cell))

        section = {}
        for prefix in ("HitBox01", "HurtBox01"):
            box = box_fields(sections.get(name, {}), prefix)
            if box:
                x1, y1, x2, y2 = box
                if flip:
                    x1, x2 = -x2, -x1
                for axis, value in zip(("x1", "y1", "x2", "y2"), (x1, y1 + dy, x2, y2 + dy)):
                    section[prefix + axis] = value
        boxes.append(section)
    return {
        "state": "710", "frames": frames, "times": [6] * len(frames), "boxes": boxes,
        "x_align": anchor_x, "y_align": anchor_y, "hspeed": 0, "vspeed_tenth": 0, "gravity_tenth": 0,
    }


def write_boxes(folder, loaded, stem="ryu"):
    sections = parse_chbox(folder / "chbox.ini")
    rows = []
    for state in sorted(loaded, key=lambda entry: int(entry["state"])):
        for frame_i in range(len(state["frames"])):
            if "boxes" in state:
                section = state["boxes"][frame_i]
            else:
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
    if stem == "ryu":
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
            "/* Tables passed here are sorted by state, then frame. */\n"
            "const RyuBox *ryu_box_lookup(const RyuBox *boxes, u16 count, u16 state, u8 frame);\n"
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
            "const RyuBox *ryu_box_lookup(const RyuBox *boxes, u16 count, u16 state, u8 frame) {\n"
            "    u16 first = 0;\n"
            "    while (first < count) {\n"
            "        u16 mid = first + (count - first) / 2;\n"
            "        const RyuBox *pose = &boxes[mid];\n"
            "        if (pose->state == state && pose->frame == frame) {\n"
            "            return pose;\n"
            "        }\n"
            "        if (pose->state < state || (pose->state == state && pose->frame < frame)) {\n"
            "            first = mid + 1;\n"
            "        } else {\n"
            "            count = mid;\n"
            "        }\n"
            "    }\n"
            "    return 0;\n"
            "}\n"
            "\n"
            "const RyuBox *ryu_box(u16 state, u8 frame) {\n"
            "    return ryu_box_lookup(ryu_boxes, sizeof ryu_boxes / sizeof ryu_boxes[0], state, frame);\n"
            "}\n"
        )
        return
    guard = stem.upper()
    (OUT_INC / f"{stem}_boxes.h").write_text(
        f"#ifndef {guard}_BOXES_H\n"
        f"#define {guard}_BOXES_H\n"
        "\n"
        "#include \"ryu_boxes.h\"\n"
        "\n"
        f"const RyuBox *{stem}_box(u16 state, u8 frame);\n"
        "\n"
        "#endif\n"
    )
    (ROOT / "genesis" / "src" / f"{stem}_boxes.c").write_text(
        f"#include \"{stem}_boxes.h\"\n"
        "\n"
        f"static const RyuBox {stem}_boxes[] = {{\n"
        + "".join(rows)
        + "};\n"
        "\n"
        f"const RyuBox *{stem}_box(u16 state, u8 frame) {{\n"
        f"    return ryu_box_lookup({stem}_boxes, sizeof {stem}_boxes / sizeof {stem}_boxes[0], state, frame);\n"
        "}\n"
    )


def fill_hadouken_frames(state):
    frames = state["frames"]
    # Alternate frames contain streaks and flashes. Keep the preceding
    # fireball underneath them so its core stays visible throughout the loop.
    for index in range(1, len(frames), 2):
        width, height, effect = frames[index]
        base_width, base_height, base = frames[index - 1]
        if (width, height) != (base_width, base_height):
            raise SystemExit("Hadouken effect and base frame sizes must match")
        frames[index] = (
            width, height,
            [pixel if opaque(pixel) else under for pixel, under in zip(effect, base)],
        )


def own_palette(state, first_index=1):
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
    capacity = 16 - first_index
    if len(colors) > capacity:
        raise SystemExit(f"state {state['state']} uses {len(colors)} colors; only {capacity} slots are available")
    palette = [(0, 0, 0)] * first_index + colors
    while len(palette) < 16:
        palette.append((0, 0, 0))
    return palette, {rgb: i for i, rgb in enumerate(colors, start=first_index)}


def pack(char_name, states, stem="ryu"):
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
    color_index = {}
    vdp_indices = {}
    for state in loaded:
        if state["state"] in own:
            continue
        for _width, _height, pixels in state["frames"]:
            for pixel in pixels:
                if not opaque(pixel):
                    continue
                rgb = pixel[:3]
                if rgb in color_index:
                    continue
                # CharTemplate shares PAL3 with the projectile. Reuse colors
                # that differ only in bits the VDP does not display.
                key = tuple(channel >> 5 for channel in rgb) if stem == "tpl" else rgb
                if key not in vdp_indices:
                    colors.append(rgb)
                    vdp_indices[key] = len(colors)
                color_index[rgb] = vdp_indices[key]
    palette_limit = 7 if stem == "tpl" else 15
    if len(colors) > palette_limit:
        raise SystemExit(f"{char_name} uses {len(colors)} colors; {palette_limit} slots are available")
    palette = [(0, 0, 0)] + colors
    while len(palette) < 16:
        palette.append((0, 0, 0))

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
            first_index = 1
            if char_name == "RyuSSF2T" and state["state"] == "701":
                fill_hadouken_frames(state)
                # PAL3 slots 1 through 7 belong to CharTemplate in mixed matches.
                first_index = 8
            sheet_palette, sheet_index = own_palette(state, first_index)
        sheet_w, sheet = paint(state, box, sheet_index)
        name = f"{stem}_{state['state']}"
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
        print(f"{char_name} {state['state']}: {len(state['frames'])} frames, {box['cell_w']}x{box['cell_h']}, {len(set(sheet_index.values()))} colors")

    face = folder / "000_01.png"
    if stem != "ryu" and face.exists():
        fw, fh, pixels = load_frame(face)
        cell = 16
        face_palette = palette[:]
        face_colors = {rgb: index for index, rgb in enumerate(colors, start=1)}
        border_color = (180, 162, 132)
        if border_color not in face_colors and len(face_colors) < palette_limit:
            face_colors[border_color] = len(face_colors) + 1
            face_palette[face_colors[border_color]] = border_color
        border = face_colors.get(border_color, palette_limit)
        sheet = bytearray([border]) * (cell * cell)
        for y in range(1, cell - 1):
            sy = (y - 1) * fh // (cell - 2)
            for x in range(1, cell - 1):
                sx = (x - 1) * fw // (cell - 2)
                pixel = pixels[sy * fw + sx]
                if not opaque(pixel):
                    sheet[y * cell + x] = 0
                    continue
                rgb = pixel[:3]
                if rgb not in face_colors and len(face_colors) < palette_limit:
                    face_colors[rgb] = len(face_colors) + 1
                    face_palette[face_colors[rgb]] = rgb
                index = face_colors.get(rgb)
                if index is None:
                    closest = min(face_colors, key=lambda color: sum((a - b) ** 2 for a, b in zip(color, rgb)))
                    index = face_colors[closest]
                sheet[y * cell + x] = index
        write_indexed(gfx / f"{stem}_face.png", cell, cell, sheet, face_palette)
        res_lines.append(f'SPRITE {stem}_face "gfx/{stem}_face.png" 2 2 NONE 0\n')

    (OUT_RES / f"{stem}.res").write_text("".join(res_lines))
    if stem == "ryu":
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
        return
    guard = stem.upper()
    (OUT_INC / f"{stem}_moves.h").write_text(
        f"#ifndef {guard}_MOVES_H\n"
        f"#define {guard}_MOVES_H\n"
        "\n"
        "#include \"ryu_moves.h\"\n"
        "\n"
        f"extern const RyuMove {stem}_moves[];\n"
        f"extern const u16 {stem}_move_count;\n"
        "\n"
        "#endif\n"
    )
    (ROOT / "genesis" / "src" / f"{stem}_moves.c").write_text(
        f"#include \"{stem}_moves.h\"\n"
        f"#include \"{stem}.h\"\n"
        "\n"
        + "".join(time_lines)
        + f"\nconst RyuMove {stem}_moves[] = {{\n"
        + "".join(table_lines)
        + "};\n"
        f"const u16 {stem}_move_count = sizeof {stem}_moves / sizeof {stem}_moves[0];\n"
    )
    write_boxes(folder, loaded, stem)


if __name__ == "__main__":
    args = sys.argv[1:]
    stem = "ryu"
    if args and args[0] == "--stem":
        stem = args[1]
        args = args[2:]
    character = args[0] if args else "RyuSSF2T"
    states = args[1:] if len(args) > 1 else ["100"]
    pack(character, states, stem)
