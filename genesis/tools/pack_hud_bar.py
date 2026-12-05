#!/usr/bin/env python3
"""Pack the life-bar frame.

Desktop draws spr_bg_bar.png, 550x40, centered at y 0 on the doubled HUD.
Half of that is 275x20 at x 22. A Genesis sprite frame must be under 32
tiles, and a full 275px wing plus the clock and the portraits passes the
320 sprite pixels on one line. The visible wings are the two pieces beside
the clock: 120px on the left and 112px on the right, 16px tall. Magenta
and low alpha are transparent. The pixels use the Ryu palette on PAL2.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pack_clock
import pack_pips
import pack_state

SOURCE = pack_state.ROOT / "data" / "system" / "spr_bg_bar.png"
# Halved frame origin. The clock sprites own x 145..179, so the wings stop there.
ORIGIN_X = 22
LEFT = (0, 120, 22)       # local x, width, screen x
RIGHT = (163, 112, 185)   # local x 163..274, beside the clock
CROP_H = 16


def crop(indices, stride, x, width):
    out = bytearray(width * CROP_H)
    opaque = 0
    for y in range(CROP_H):
        src = y * stride + x
        dst = y * width
        out[dst:dst + width] = indices[src:src + width]
        opaque += sum(1 for value in out[dst:dst + width] if value)
    return out, opaque


def pack():
    palette = pack_pips.load_palette()
    width, height, pixels, transparent = pack_clock.read_rgba(SOURCE)
    cell, _cell_h, indices, _opaque = pack_pips.shrink(width, height, pixels, transparent, palette)
    gfx = pack_state.OUT_RES / "gfx"
    gfx.mkdir(parents=True, exist_ok=True)
    lines = []
    for name, (local_x, piece_w, _screen_x) in (("hud_bar_l", LEFT), ("hud_bar_r", RIGHT)):
        piece, opaque = crop(indices, cell, local_x, piece_w)
        pack_state.write_indexed(gfx / f"{name}.png", piece_w, CROP_H, piece, palette)
        lines.append(f'SPRITE {name} "gfx/{name}.png" {piece_w // 8} {CROP_H // 8} NONE 0\n')
        print(f"{name}: {piece_w}x{CROP_H}, opaque {opaque}")
    (pack_state.OUT_RES / "hud_bar.res").write_text("".join(lines))


if __name__ == "__main__":
    pack()
