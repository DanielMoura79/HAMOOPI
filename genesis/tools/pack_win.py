#!/usr/bin/env python3
"""Pack the match-result splashes.

Desktop draws spr_splash_p1win.png, spr_splash_p2win.png, and
spr_splash_draw.png (300x100) at (170, 190). The ROM keeps the brush
word, scaled into a 160x40 cell and painted with the palette 0 colors
already loaded for the FIGHT splash.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_fight
import pack_state

CELL_W = 160
CELL_H = 40
NAMES = ("p1win", "p2win", "draw")


def main():
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    lines = []
    for name in NAMES:
        src = pack_state.ROOT / "data" / "system" / f"spr_splash_{name}.png"
        width, height, pixels = pack_fight.load_pixels(src)
        box = pack_fight.opaque_box(width, height, pixels)
        cell, dest_w, dest_h = pack_fight.scale_box(
            width, height, pixels, box, CELL_W, CELL_H
        )
        symbol = f"splash_{name}"
        pack_state.write_indexed(gfx / f"{symbol}.png", CELL_W, CELL_H, cell, pack_fight.PAL0)
        lines.append(
            f'SPRITE {symbol} "gfx/{symbol}.png" {CELL_W // 8} {CELL_H // 8} NONE 0\n'
        )
        print(f"{symbol}: {dest_w}x{dest_h} in a {CELL_W}x{CELL_H} cell, source box {box}")
    (pack_state.OUT_RES / "splash_win.res").write_text("".join(lines))


if __name__ == "__main__":
    main()
