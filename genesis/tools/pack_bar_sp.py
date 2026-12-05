#!/usr/bin/env python3
"""Pack the special-bar frame.

Desktop draws spr_bg_bar_sp.png at (0, 440) and the h-flipped copy at (480, 440)
on the doubled HUD. Half of 160x40 is 80x20. Index 0 is transparent. The pixels
use the Ryu palette on PAL2.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_pips
import pack_state

SOURCE = pack_state.ROOT / "data" / "system" / "spr_bg_bar_sp.png"


def pack():
    palette = pack_pips.load_palette()
    line = pack_pips.pack_one(SOURCE, "bar_sp", palette)
    (pack_state.OUT_RES / "bar_sp.res").write_text(line)


if __name__ == "__main__":
    pack()
