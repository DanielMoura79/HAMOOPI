#!/usr/bin/env python3
"""Pack the bezel for the special gauge and its stock digit."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_hud_bar
import pack_pips
import pack_state


def pack():
    width = 80
    height = pack_hud_bar.FRAME_HEIGHT
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    frame = pack_hud_bar.meter_frame(width, 16, 56)
    pack_state.write_indexed(gfx / "bar_sp.png", width, height, frame, pack_pips.load_palette())
    (pack_state.OUT_RES / "bar_sp.res").write_text('SPRITE bar_sp "gfx/bar_sp.png" 10 2 NONE 0\n')


if __name__ == "__main__":
    pack()
