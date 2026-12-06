#!/usr/bin/env python3
"""Pack the ROUND 1, 2, and 3 splashes.

Desktop draws spr_splash_roundN.png (300x210) at (170, 80). The ROM keeps
the brush circle, the word, and the digit, scaled into a 128x96 cell and
painted with the palette 0 colors already loaded for the FIGHT splash.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_fight
import pack_state

CELL_W = 128
CELL_H = 96


def main():
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    lines = []
    for number in (1, 2, 3):
        src = pack_state.ROOT / "data" / "system" / f"spr_splash_round{number}.png"
        width, height, pixels = pack_fight.load_pixels(src)
        box = pack_fight.opaque_box(width, height, pixels)
        cell, dest_w, dest_h = pack_fight.scale_box(
            width, height, pixels, box, CELL_W, CELL_H
        )
        name = f"splash_round{number}"
        pack_state.write_indexed(gfx / f"{name}.png", CELL_W, CELL_H, cell, pack_fight.PAL0)
        lines.append(
            f'SPRITE {name} "gfx/{name}.png" {CELL_W // 8} {CELL_H // 8} NONE 0\n'
        )
        print(f"{name}: {dest_w}x{dest_h} in a {CELL_W}x{CELL_H} cell, source box {box}")
    (pack_state.OUT_RES / "splash_round.res").write_text("".join(lines))


if __name__ == "__main__":
    main()
