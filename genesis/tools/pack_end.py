#!/usr/bin/env python3
"""Pack the KO, PERFECT, and TIME OVER splashes.

Desktop draws spr_splash_ko.png (300x100) at (170, 120),
spr_splash_perfect.png (300x100) at (170, 100), and
spr_splash_time_over.png (300x100) at (170, 190). The ROM keeps the brush
word, scaled into a cell that fits the ROUND sprite's tile block, and
paints it with the palette 0 colors already loaded for the FIGHT splash.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_fight
import pack_state

# name, cell width, cell height. Each stays under the 141 tiles ROUND 1 holds.
ITEMS = (
    ("ko", 128, 56),
    ("perfect", 160, 24),
    ("time_over", 160, 24),
)


def main():
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    lines = []
    for name, cell_w, cell_h in ITEMS:
        src = pack_state.ROOT / "data" / "system" / f"spr_splash_{name}.png"
        width, height, pixels = pack_fight.load_pixels(src)
        box = pack_fight.opaque_box(width, height, pixels)
        cell, dest_w, dest_h = pack_fight.scale_box(
            width, height, pixels, box, cell_w, cell_h
        )
        symbol = f"splash_{name}"
        pack_state.write_indexed(gfx / f"{symbol}.png", cell_w, cell_h, cell, pack_fight.PAL0)
        lines.append(
            f'SPRITE {symbol} "gfx/{symbol}.png" {cell_w // 8} {cell_h // 8} NONE 0\n'
        )
        print(f"{symbol}: {dest_w}x{dest_h} in a {cell_w}x{cell_h} cell, source box {box}")
    (pack_state.OUT_RES / "splash_end.res").write_text("".join(lines))


if __name__ == "__main__":
    main()
