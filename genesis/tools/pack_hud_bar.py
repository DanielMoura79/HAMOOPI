#!/usr/bin/env python3
"""Pack a mirrored life-bar bezel around the 120x8 fill."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_pips
import pack_state

FRAME_HEIGHT = 16
RAILS = (1, 10, 11, 2, 11, 2, 2, 2, 2, 2, 2, 11, 2, 11, 4, 1)


def meter_frame(width, opening, span):
    pixels = bytearray(width * FRAME_HEIGHT)
    for y, color in enumerate(RAILS):
        inset = 3 if y in (0, 15) else 1 if y in (1, 14) else 0
        for x in range(inset, width - inset):
            if 4 <= y < 12 and opening <= x < opening + span:
                pixels[y * width + x] = 1
            else:
                pixels[y * width + x] = 1 if x in (inset, width - inset - 1) else color
    return pixels


def pack():
    palette = pack_pips.load_palette()
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    frame = meter_frame(128, 4, 120)
    for name in ("hud_bar_l", "hud_bar_r"):
        pack_state.write_indexed(gfx / f"{name}.png", 128, FRAME_HEIGHT, frame, palette)
    (pack_state.OUT_RES / "hud_bar.res").write_text(
        'SPRITE hud_bar_l "gfx/hud_bar_l.png" 16 2 NONE 0\n'
        'SPRITE hud_bar_r "gfx/hud_bar_r.png" 16 2 NONE 0\n'
    )


if __name__ == "__main__":
    pack()
