#!/usr/bin/env python3
"""Pack the live pad icons.

Desktop draws spr_input_0 through spr_input_13, each 18x18, in the input
history. The history covers the fight, and show_inputs defaults off. The ROM
shows the direction and the six attack buttons that are held. Half of 18 is
9, in a 16x16 cell. Index 0 and near-black stay transparent. The pixels use
palette 0, which already has the white and the blue.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_pips
import pack_state

COUNT = 14
CELL = 16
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


def nearest(color):
    best_i = 1
    best_d = None
    for index in range(1, 14):
        rgb = PAL0[index]
        dist = sum((color[n] - rgb[n]) ** 2 for n in range(3))
        if best_d is None or dist < best_d:
            best_d = dist
            best_i = index
    return best_i


def shrink(width, height, pixels, transparent):
    out_w = width // 2
    out_h = height // 2
    indices = bytearray(CELL * CELL)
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
                    color = pixels[src]
                    if color[0] < 16 and color[1] < 16 and color[2] < 16:
                        continue
                    count += 1
                    acc[0] += color[0]
                    acc[1] += color[1]
                    acc[2] += color[2]
            if count == 0:
                continue
            color = (acc[0] // count, acc[1] // count, acc[2] // count)
            indices[y * CELL + x] = nearest(color)
            opaque += 1
    return indices, opaque


def pack():
    sheet = bytearray(CELL * COUNT * CELL)
    for number in range(COUNT):
        path = pack_state.ROOT / "data" / "system" / f"spr_input_{number}.png"
        width, height, pixels, transparent = pack_pips.read_indexed(path)
        cell, opaque = shrink(width, height, pixels, transparent)
        for y in range(CELL):
            src = y * CELL
            dst = y * (CELL * COUNT) + number * CELL
            sheet[dst:dst + CELL] = cell[src:src + CELL]
        print(f"input {number}: opaque {opaque}")
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    pack_state.write_indexed(gfx / "input.png", CELL * COUNT, CELL, sheet, PAL0)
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
