#!/usr/bin/env python3
"""Pack the life-bar gradients.

Desktop blits spr_energy_bar_full.png and spr_energy_red_bar_full.png,
250x40, cropped by the energy width. Half of that is 125x20. The ROM bar
is 120x8, fifteen tiles on palette 0. Each column takes the average color
of the opaque pixels in that source column. Palette 0 already holds the
bar, spark, special, and shadow colors, so the tiles only store indices.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_clock
import pack_state

# Indices 1..13 of PAL0, as main.c and spark_pal.h load them.
PAL0 = {
    1: (0xC0, 0x20, 0x20),
    2: (0xF0, 0xD0, 0x40),
    3: (0xFF, 0x33, 0x33),
    4: (0xFF, 0x66, 0x44),
    5: (0xFF, 0xAA, 0x99),
    6: (0xFF, 0xDD, 0xBB),
    7: (0xFF, 0x88, 0x66),
    8: (0xFF, 0xFF, 0x99),
    9: (0xFF, 0xFF, 0xCC),
    10: (0xFF, 0xFF, 0xFF),
    11: (0xFF, 0xDD, 0x66),
    12: (0xB3, 0xD7, 0xFF),
    13: (0x7C, 0x67, 0x48),
}
TILES = 15
WIDTH = TILES * 8
FRONT = pack_state.ROOT / "data" / "system" / "spr_energy_bar_full.png"
RED = pack_state.ROOT / "data" / "system" / "spr_energy_red_bar_full.png"


def nearest(color):
    best_i = 1
    best_d = None
    for index, rgb in PAL0.items():
        dist = sum((color[n] - rgb[n]) ** 2 for n in range(3))
        if best_d is None or dist < best_d:
            best_d = dist
            best_i = index
    return best_i


def columns(path):
    width, height, pixels, transparent = pack_clock.read_rgba(path)
    out = []
    for x in range(WIDTH):
        acc = [0, 0, 0]
        count = 0
        for y in range(height // 2):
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
            out.append(0)
            continue
        color = (acc[0] // count, acc[1] // count, acc[2] // count)
        out.append(nearest(color))
    return out


def tiles(indices):
    words = []
    for tile in range(TILES):
        word = 0
        for x in range(8):
            word = (word << 4) | indices[tile * 8 + x]
        words.append(word)
    return words


def pack():
    front = columns(FRONT)
    red = columns(RED)
    front_tiles = tiles(front)
    red_tiles = tiles(red)
    header = pack_state.ROOT / "genesis" / "inc" / "life_bar.h"
    body = ["#ifndef LIFE_BAR_H", "#define LIFE_BAR_H", "", f"#define LIFE_TILES {TILES}", ""]
    for name, words in (("life_front", front_tiles), ("life_red", red_tiles)):
        body.append(f"static const u32 {name}[LIFE_TILES] = {{")
        body.append("    " + ", ".join(f"0x{word:08X}" for word in words))
        body.append("};")
        body.append("")
    body.append("#endif")
    body.append("")
    header.write_text("\n".join(body))
    print("front", "".join(f"{n:X}" for n in front))
    print("red  ", "".join(f"{n:X}" for n in red))
    print(f"life_bar.h: {TILES} tiles each")


if __name__ == "__main__":
    pack()
