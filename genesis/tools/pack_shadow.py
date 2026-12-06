#!/usr/bin/env python3
"""Pack the floor shadow for each Ryu state.

Desktop stretches the current sprite to one fifth of its height and paints
the opaque pixels black. These sheets keep that squash, in the same cell
width and pivot as the fighter, so the shadow sits on the same anchor.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_state

# PAL0 index 13 is free. 0x7C6748 is the tan floor 0xCCAA77 under black at 100/255.
SHADOW_INDEX = 13
SHADOW_RGB = (0x7C, 0x67, 0x48)


def tokens(argv):
    names = []
    for token in argv:
        if token.startswith("own:"):
            names.append(token.split(":", 1)[1])
        else:
            names.append(token)
    return names


def squash(state, box):
    cell_w = box["cell_w"]
    origin_x = box["anchor_x"] - state["x_align"]
    visuals = []
    frames = []
    for width, height, pixels in state["frames"]:
        visual = max(1, height // 5)
        visuals.append(visual)
        rows = []
        for sy in range(visual):
            src_y = (sy * height) // visual
            row = bytearray(cell_w)
            for x in range(width):
                pixel = pixels[src_y * width + x]
                if pack_state.opaque(pixel):
                    dx = origin_x + x
                    if 0 <= dx < cell_w:
                        row[dx] = SHADOW_INDEX
            rows.append(row)
        frames.append(rows)
    tile_h = ((max(visuals) + 7) // 8) * 8
    sheet_w = cell_w * len(frames)
    sheet = bytearray(sheet_w * tile_h)
    for frame_i, rows in enumerate(frames):
        base_x = frame_i * cell_w
        for sy, row in enumerate(rows):
            start = sy * sheet_w + base_x
            sheet[start:start + cell_w] = row
    return sheet_w, tile_h, visuals, sheet


def pack(char_name, states, stem="shadow", tatsumaki=None):
    folder = pack_state.CHARS / char_name
    donor = pack_state.CHARS / tatsumaki if tatsumaki else None
    loaded = [pack_state.load_state(folder, state, donor) for state in states]
    palette = [(0, 0, 0)] * 16
    palette[SHADOW_INDEX] = SHADOW_RGB
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    pack_state.OUT_INC.mkdir(parents=True, exist_ok=True)

    res_lines = []
    visual_lines = []
    table_lines = []
    for state in loaded:
        box = pack_state.cell_box(state)
        sheet_w, tile_h, visuals, sheet = squash(state, box)
        name = f"{stem}_sh_{state['state']}" if stem != "shadow" else f"shadow_{state['state']}"
        pack_state.write_indexed(gfx / f"{name}.png", sheet_w, tile_h, sheet, palette)
        res_lines.append(
            f'SPRITE {name} "gfx/{name}.png" {box["cell_w"] // 8} {tile_h // 8} NONE 0\n'
        )
        visual_list = ", ".join(str(value) for value in visuals)
        visual_lines.append(f"static const u8 {name}_h[] = {{ {visual_list} }};\n")
        table_lines.append(
            "    {{ {state}, {frames}, {anchor_x}, {cell_w}, {name}_h, &{name} }},\n".format(
                state=state["state"],
                frames=len(visuals),
                anchor_x=box["anchor_x"],
                cell_w=box["cell_w"],
                name=name,
            )
        )
        print(f"shadow {state['state']}: {len(visuals)} frames, {box['cell_w']}x{tile_h}, visual {max(visuals)}")

    if stem != "shadow":
        (pack_state.OUT_RES / f"{stem}_shadow.res").write_text("".join(res_lines))
        guard = stem.upper()
        (pack_state.OUT_INC / f"{stem}_shadow_moves.h").write_text(
            f"#ifndef {guard}_SHADOW_MOVES_H\n"
            f"#define {guard}_SHADOW_MOVES_H\n"
            "\n"
            "#include \"shadow_moves.h\"\n"
            "\n"
            f"const ShadowMove *{stem}_shadow_move(u16 state);\n"
            "\n"
            "#endif\n"
        )
        (pack_state.ROOT / "genesis" / "src" / f"{stem}_shadow_moves.c").write_text(
            f"#include \"{stem}_shadow_moves.h\"\n"
            f"#include \"{stem}_shadow.h\"\n"
            "\n"
            + "".join(visual_lines)
            + f"\nstatic const ShadowMove {stem}_shadow_moves[] = {{\n"
            + "".join(table_lines)
            + "};\n"
            "\n"
            f"const ShadowMove *{stem}_shadow_move(u16 state) {{\n"
            "    u16 i;\n"
            f"    u16 count = sizeof {stem}_shadow_moves / sizeof {stem}_shadow_moves[0];\n"
            "    for (i = 0; i < count; i++) {\n"
            f"        if ({stem}_shadow_moves[i].state == state) {{\n"
            f"            return &{stem}_shadow_moves[i];\n"
            "        }\n"
            "    }\n"
            "    return 0;\n"
            "}\n"
        )
        return

    (pack_state.OUT_RES / "shadow.res").write_text("".join(res_lines))
    (pack_state.OUT_INC / "shadow_pal.h").write_text(
        "#ifndef SHADOW_PAL_H\n"
        "#define SHADOW_PAL_H\n"
        "\n"
        "/* PAL0 index 13. Tan floor under the desktop black blender (100/255). */\n"
        "#define SHADOW_COLOR_INDEX 13\n"
        "#define SHADOW_RGB 0x7C6748\n"
        "\n"
        "#endif\n"
    )
    (pack_state.OUT_INC / "shadow_moves.h").write_text(
        "#ifndef SHADOW_MOVES_H\n"
        "#define SHADOW_MOVES_H\n"
        "\n"
        "#include <genesis.h>\n"
        "\n"
        "typedef struct {\n"
        "    u16 state;\n"
        "    u8 frames;\n"
        "    u16 anchor_x;\n"
        "    u16 cell_w;\n"
        "    const u8 *visual_h;\n"
        "    const SpriteDefinition *sprite;\n"
        "} ShadowMove;\n"
        "\n"
        "const ShadowMove *shadow_move(u16 state);\n"
        "\n"
        "#endif\n"
    )
    (pack_state.ROOT / "genesis" / "src" / "shadow_moves.c").write_text(
        "#include \"shadow_moves.h\"\n"
        "#include \"shadow.h\"\n"
        "\n"
        + "".join(visual_lines)
        + "\nstatic const ShadowMove shadow_moves[] = {\n"
        + "".join(table_lines)
        + "};\n"
        "\nconst ShadowMove *shadow_move(u16 state) {\n"
        "    u16 i;\n"
        "    u16 count = sizeof shadow_moves / sizeof shadow_moves[0];\n"
        "    for (i = 0; i < count; i++) {\n"
        "        if (shadow_moves[i].state == state) {\n"
        "            return &shadow_moves[i];\n"
        "        }\n"
        "    }\n"
        "    return 0;\n"
        "}\n"
    )


if __name__ == "__main__":
    args = sys.argv[1:]
    stem = "shadow"
    if args and args[0] == "--stem":
        stem = args[1]
        args = args[2:]
    character = args[0] if args else "RyuSSF2T"
    names = tokens(args[1:]) if len(args) > 1 else ["100"]
    pack(character, names, stem)
