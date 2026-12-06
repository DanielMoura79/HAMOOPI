#!/usr/bin/env python3
"""Pack one character state into an SGDK sprite sheet.

Reads data/chars/<name>/<state>_*.png and the matching char.lua section.
Writes a 16-color sheet (index 0 transparent), the .res entry, and a small
header with the frame times and the pivot.
"""

import os
import struct
import sys
import zlib
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/config"))
from lua_config import read_config

cached_config = lru_cache(maxsize=16)(read_config)
CHARS = ROOT / "data" / "chars"
PACK_ROOT = Path(os.environ.get("HAMOOPI_PACK_ROOT", ROOT))
OUT_RES = PACK_ROOT / "genesis" / "res"
OUT_DATA = PACK_ROOT / "src" / "game_data" / "combat"
OUT_PRESENTATION = PACK_ROOT / "src" / "game_data" / "presentation"
OUT_INC = PACK_ROOT / "genesis" / "inc"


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
    values = cached_config(path).get(state, {})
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


def load_state(folder, state, tatsumaki=None):
    if tatsumaki and state == "710" and not (folder / "710_00.png").is_file():
        return load_ryu_tatsumaki(folder, tatsumaki)
    config = parse_section(folder / "char.lua", state)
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
        times.append(int(config.get(f"FrameTime_{frame_i:02d}", 4)))
    return {
        "state": state,
        "config": config,
        "frames": frames,
        "times": times,
        "x_align": int(config["XAlign"]),
        "y_align": int(config["YAlign"]),
        "hspeed": int(float(config.get("Hspeed", 0))),
        "vspeed_tenth": tenth(config.get("Vspeed")),
        "gravity_tenth": tenth(config.get("Gravity")),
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
    return {section: {key: int(float(value)) for key, value in box.items()}
            for section, box in cached_config(path).items()}


def box_fields(section, prefix):
    keys = [prefix + "x1", prefix + "y1", prefix + "x2", prefix + "y2"]
    if not all(key in section for key in keys):
        return None
    return [section[key] for key in keys]


def load_ryu_tatsumaki(folder, donor):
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
    sections = parse_chbox(folder / "chbox.lua")
    for name, flip, dy in sequence:
        source = parse_section(folder / "char.lua", name.split("_")[0])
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
    config = cached_config(donor / "char.lua").get("710", {})
    times = [int(config.get(f"FrameTime_{frame:02d}", 6)) for frame in range(len(frames))]
    return {
        "state": "710", "frames": frames, "times": times, "boxes": boxes, "config": config,
        "special_config": cached_config(donor / "special.lua"),
        "x_align": anchor_x, "y_align": anchor_y, "hspeed": 0, "vspeed_tenth": 0, "gravity_tenth": 0,
    }


def box_table(folder, loaded, stem):
    sections = parse_chbox(folder / "chbox.lua")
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
    return (
        f"static const FightBox {stem}_boxes[] = {{\n"
        + "".join(rows)
        + "};\n"
    )


def c_row(values):
    return "{ " + ", ".join(str(value) for value in values) + " }"


def special_table(loaded, specials, stem):
    declarations, moves, commands = [], [], []
    states = {state["state"]: state for state in loaded if int(state["state"]) >= 700}
    states.setdefault("701", {"times": [], "config": {}})
    for state, data in sorted(states.items()):
        source = data.get("special_config", specials)
        config = source.get(state, {})
        char = data["config"]
        name = f"{stem}_{state}"
        times = data["times"]

        directions = [int(config[f"c{i}"]) for i in range(1, 17) if config.get(f"c{i}")]
        buttons = [int(config[f"b{i}"]) for i in range(1, 17) if config.get(f"b{i}")]
        alternate = [int(step) for step in config.get("AlternateCommand", "").split()]
        for suffix, steps in (("command", directions + [-button for button in buttons]),
                              ("alternate", alternate)):
            if steps and state.endswith("0"):
                if len(steps) > 16 or any(not -8 <= step <= 9 or not step for step in steps) or steps[-1] >= 0:
                    raise SystemExit(f"{stem} special {state}: invalid {suffix}")
                symbol = f"{name}_{suffix}"
                declarations.append(f"static const int {symbol}[] = {c_row(steps)};\n")
                commands.append(c_row((symbol, len(steps), state)))

        variants = []
        for tier in range(1, 4):
            prefix = f"V{tier}_FrameTime_"
            symbol = "0"
            if any(f"{prefix}{i:02d}" in char for i in range(len(times))):
                values = [int(char.get(f"{prefix}{i:02d}", tick)) for i, tick in enumerate(times)]
                symbol = f"{name}_tier{tier}"
                declarations.append(f"static const FightU8 {symbol}[] = {c_row(values)};\n")
            variants.append(symbol)

        frames = []
        for i in range(len(times)):
            frame = source.get(f"{state}_{i:02d}", {})
            flags = sum(1 << bit for bit, field in enumerate(
                ("HSpeed", "VSpeed", "Gravity", "Visible", "HitType", "HitStack")) if field in frame)
            frames.append(c_row((flags, int(frame.get("HSpeed", 0)), tenth(frame.get("VSpeed")),
                                 tenth(frame.get("Gravity")), int(frame.get("X", 0)), tenth(frame.get("Y")),
                                 int(frame.get("EnergyChange", 0)), int(frame.get("SpecialChange", 0)),
                                 int(frame.get("ChangeState", 0)), int(frame.get("Visible", 1)),
                                 int(frame.get("HitType") == "Fall"), int(frame.get("HitStack") == "Single"), 0, 0)))
        frame_symbol = "0"
        if any(f"{state}_{i:02d}" in source for i in range(len(times))):
            frame_symbol = f"{name}_frames"
            declarations.append(f"static const FightFrameSettings {frame_symbol}[] = {{\n    "
                                + ",\n    ".join(frames) + "\n};\n")
        damages = [int(config.get(f"V{i}_Damage") or char.get(f"V{i}_Damage", 0)) for i in range(1, 4)]
        settings = c_row((frame_symbol, c_row(variants), int(char.get("Damage", 0)), c_row(damages),
                          int(config.get("HitPause", 0)),
                          sum(int(section.get(key, 0)) for section in (char, config) for key in ("Energy", "EnergyChange")),
                          sum(int(section.get(key, 0)) for section in (char, config) for key in ("Special", "SpecialChange")),
                          int(config.get("ChangeState", 0)), int(config.get("Visible", 1)),
                          int(config.get("HitType") == "Fall"), int(config.get("HitStack") == "Single")))
        moves.append(c_row((state, settings)))

    projectile = specials.get("701", {})
    release = int(specials.get("700", {}).get("ThrowFireball", 1))
    if "700" in states and not 0 <= release < len(states["700"]["times"]):
        raise SystemExit(f"{stem} special 700: ThrowFireball must refer to a packed frame")
    declarations.append(f"static const FightSpecialMove {stem}_special_moves[] = {{\n    "
                        + ",\n    ".join(moves) + "\n};\n")
    command_symbol = "0"
    if commands:
        command_symbol = f"{stem}_commands"
        declarations.append(f"static const FightCommand {command_symbol}[] = {{\n    "
                            + ",\n    ".join(commands) + "\n};\n")
    rules = c_row((f"{stem}_special_moves", command_symbol, len(moves), len(commands), release,
                   int(projectile.get("HSpeed", 4)), int(projectile.get("VSpeed", 0))))
    declarations.append(f"static const FightSpecialRules {stem}_specials = {rules};\n")
    return "\n" + "".join(declarations)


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


def pack(char_name, states, stem="ryu", tatsumaki=None):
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
    loaded = [load_state(folder, state, CHARS / tatsumaki if tatsumaki else None) for state in names]
    specials = cached_config(folder / "special.lua")
    for state in loaded:
        if int(state["state"]) >= 700:
            section = state.get("special_config", specials).get(state["state"], {})
            state["hspeed"] = int(section.get("HSpeed", 0))
            state["vspeed_tenth"] = tenth(section.get("VSpeed"))
            state["gravity_tenth"] = tenth(section.get("Gravity"))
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
    (PACK_ROOT / "genesis" / "src").mkdir(parents=True, exist_ok=True)

    res_lines = []
    time_lines = []
    table_lines = []
    art_lines = []
    pose_lines = []
    for state in loaded:
        box = cell_box(state)
        sheet_palette = palette
        sheet_index = color_index
        if state["state"] in own:
            first_index = 1
            if stem == "ryu" and state["state"] == "701":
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
        time_lines.append(f"static const FightU8 {name}_time[] = {{ {time_list} }};\n")
        table_lines.append(
            "    {{ {state}, {frames}, {hspeed}, {vspeed}, {gravity}, {name}_time }},\n".format(
                state=state["state"],
                frames=len(state["frames"]),
                hspeed=state["hspeed"],
                vspeed=state["vspeed_tenth"],
                gravity=state["gravity_tenth"],
                name=name,
            )
        )
        pose_lines.append(f"    {{ {box['anchor_x']}, {box['anchor_y']}, {box['cell_w']} }},\n")
        art_lines.append(f"    &{name},\n")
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
    projectile = specials.get("701", {})
    x, y = int(projectile.get("LocalPosX", 0)), int(projectile.get("LocalPosY", 0))
    sound = "SHORYU" if stem == "ryu" else "TPL_SHORYU"
    (OUT_DATA / f"{stem}_data.c").write_text(
        '#include "roster.h"\n\n'
        + "".join(time_lines)
        + f"\nstatic const FightMove {stem}_moves[] = {{\n"
        + "".join(table_lines)
        + "};\n\n"
        + box_table(folder, loaded, stem)
        + special_table(loaded, specials, stem)
        + f"\nconst FightMoveset {stem}_moveset = {{\n"
        f"    {stem}_moves, sizeof {stem}_moves / sizeof {stem}_moves[0],\n"
        f"    {stem}_boxes, sizeof {stem}_boxes / sizeof {stem}_boxes[0],\n"
        f"    &ryu_moveset, {x}, {y}, 0, FIGHT_SOUND_{sound}, 0, &{stem}_specials, 0\n"
        "};\n"
    )
    (OUT_PRESENTATION / f"{stem}_poses.c").write_text(
        '#include "../../presentation/combat_pose.h"\n\n'
        f"const CombatPoseAnchor {stem}_pose_anchors[] = {{\n"
        + "".join(pose_lines)
        + "};\n"
    )
    (PACK_ROOT / "genesis" / "src" / f"{stem}_art.c").write_text(
        f'#include "{stem}.h"\n\n'
        f"const SpriteDefinition *const {stem}_sprites[] = {{\n"
        + "".join(art_lines)
        + "};\n"
    )


if __name__ == "__main__":
    args = sys.argv[1:]
    stem = "ryu"
    if args and args[0] == "--stem":
        stem = args[1]
        args = args[2:]
    character = args[0] if args else "RyuSSF2T"
    states = args[1:] if len(args) > 1 else ["100"]
    pack(character, states, stem)
