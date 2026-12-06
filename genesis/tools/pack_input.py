#!/usr/bin/env python3
"""Draw the Genesis live input icons and debug markers in palette 0."""

import pack_state

CELL = 16
BLACK = 14  # Index 0 is transparent.
WHITE = 15
GOLD = 11
CYAN = 12
CORAL = 4
PAL0 = [
    (0x00, 0x00, 0x00),
    (0xC0, 0x20, 0x20),
    (0xF0, 0xD0, 0x40),
    (0xFF, 0x33, 0x33),
    (0xFF, 0x66, 0x44),
    (0xFF, 0xAA, 0x99),
    (0xFF, 0xDD, 0xBB),
    (0xFF, 0x88, 0x66),
    (0xFF, 0xFF, 0x99),
    (0xFF, 0xFF, 0xCC),
    (0xFF, 0xFF, 0xFF),
    (0xFF, 0xDD, 0x66),
    (0xB3, 0xD7, 0xFF),
    (0x7C, 0x67, 0x48),
    (0x00, 0x00, 0x00),
    (0xFF, 0xFF, 0xFF),
]


# Hand-drawn at the displayed resolution. The remaining directions are
# quarter-turns of these two glyphs, in the order used by held_direction.
UP = (
    "...##...",
    "..####..",
    ".######.",
    "########",
    "...##...",
    "...##...",
    "...##...",
    "...##...",
)
UP_RIGHT = (
    "..######",
    "...#####",
    "....####",
    "...#####",
    "..###.##",
    ".###...#",
    ".##.....",
    "........",
)
BUTTONS = (
    ("..##..", ".####.", "##..##", "##..##", "######", "##..##", "##..##", "##..##"),  # A
    ("#####.", "##..##", "##..##", "#####.", "##..##", "##..##", "##..##", "#####."),  # B
    (".####.", "##..##", "##....", "##....", "##....", "##....", "##..##", ".####."),  # C
    ("##..##", "##..##", ".####.", "..##..", "..##..", ".####.", "##..##", "##..##"),  # X
    ("##..##", "##..##", "##..##", ".####.", "..##..", "..##..", "..##..", "..##.."),  # Y
    ("######", "######", "....##", "...##.", "..##..", ".##...", "######", "######"),  # Z
)


def rotate(glyph):
    return tuple("".join(column) for column in zip(*reversed(glyph)))


def draw_icon(glyph, accent):
    cell = bytearray(CELL * CELL)
    # Three centered layers give the keycap an opaque outline and a thin rim.
    for inset, corner, color in ((1, 2, BLACK), (2, 1, accent), (3, 1, BLACK)):
        size = CELL - 2 * inset
        for row in range(size):
            trim = max(0, corner - min(row, size - 1 - row))
            start = (inset + row) * CELL + inset + trim
            width = size - 2 * trim
            cell[start:start + width] = bytes([color]) * width

    left = (CELL - len(glyph[0])) // 2
    top = (CELL - len(glyph)) // 2
    for row, line in enumerate(glyph):
        for column, pixel in enumerate(line):
            if pixel == "#":
                cell[(top + row) * CELL + left + column] = WHITE
    return cell


def pack():
    directions = []
    cardinal, diagonal = UP, UP_RIGHT
    for _ in range(4):
        directions.extend((cardinal, diagonal))
        cardinal, diagonal = rotate(cardinal), rotate(diagonal)

    icons = [draw_icon(glyph, CYAN) for glyph in directions]
    # The two button rows use distinct rims while keeping every label white.
    icons.extend(draw_icon(glyph, GOLD) for glyph in BUTTONS[:3])
    icons.extend(draw_icon(glyph, CORAL) for glyph in BUTTONS[3:])
    sheet_width = CELL * len(icons)
    sheet = bytearray(sheet_width * CELL)
    for number, cell in enumerate(icons):
        for y in range(CELL):
            src = y * CELL
            dst = y * sheet_width + number * CELL
            sheet[dst:dst + CELL] = cell[src:src + CELL]
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    pack_state.write_indexed(gfx / "input.png", sheet_width, CELL, sheet, PAL0)
    # The same corner is flipped in hardware and shared by all the debug boxes.
    corners = bytearray(8 * 3 * 8)
    for frame, color in enumerate((12, 3, 11)):
        for y in range(6):
            for x in range(6):
                if x < 2 or y < 2:
                    offset = y * 24 + frame * 8 + x
                    corners[offset] = color if x == 0 or y == 0 else 14
    pack_state.write_indexed(gfx / "debug_corner.png", 24, 8, corners, PAL0)
    (pack_state.OUT_RES / "input.res").write_text(
        f'SPRITE input "gfx/input.png" {CELL // 8} {CELL // 8} NONE 0\n'
        'SPRITE debug_corner "gfx/debug_corner.png" 1 1 NONE 0\n'
    )


if __name__ == "__main__":
    pack()
