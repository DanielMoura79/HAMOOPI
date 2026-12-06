# HAMOOPIX Import

Converts characters and stages made for HAMOOPIX into the HAMOOPI `data/` format.

## Requirements

- Python 3.9+
- Pillow (`pip install pillow`)
- Lua 5.4 (`lua` on `PATH`, or set `LUA` to the interpreter)

## Usage

```bash
python3 tools/hamoopix-import/import_hamoopix.py /path/to/HAMOOPIX \
    --char ryuHD RyuHD \
    --char ryuSSF2T RyuSSF2T \
    --stage bg_GuileHD GuileHD --map-pos -105 -48
```

- `--char SRC DST` converts `HAMOOPIX/chars/SRC` into `data/chars/DST`.
- `--stage SRC DST` converts `HAMOOPIX/bgs/SRC` into `data/backgrounds/DST`.
- `--map-pos X Y` is the stage marker on the world map, relative to its center.
- `--floor-y` is the native y of the stage floor line (default 1092).

The output folder is replaced on every run. Add the imported directories to the
`characters` and `stages` lists in the [Lua catalog](../../docs/CATALOG.md).

## What the conversion does

Characters:
- Characters drawn for a 224-line screen keep their pixels and become `Type = 1`
  (doubled by the engine). Higher-resolution characters are resampled to the same
  on-screen size and become `Type = 2`.
- HAMOOPI has one pivot per state, so every frame of a state is placed on a shared
  canvas that lines up the per-frame pivots from `pivot.txt`.
- Alpha is made binary, since the engine draws sprites over a magenta color key.
- `char.txt` frame times become `FrameTime_NN`. `animA/B/C` become
  `V1/V2/V3_FrameTime_NN`. Gameplay keys (jump speed, walk speed, `HitType`) come
  from `CharTemplate/char.lua`.
- `chbox.txt` boxes become per-frame `HitBoxNN`/`HurtBoxNN`. The shared
  `DEFAULTS` body box is clipped to each frame so crouching shrinks it.
- Some states are numbered differently: standing body hit 504-506 becomes 511-513,
  crouching hit 507-509 becomes 504-506, time-over lose 615 becomes 616, and the
  710 Shoryuken becomes 720.
- Guard states (107-110, 207-210) are dropped, because the engine has no guard.
- `special.lua` is based on the template. Specials without sprites are removed, and
  the Hadouken release frame and spawn point are computed from the sprites.
- `pal/palN.png` recolors become `pallete.png`, but only for `Type = 1`
  characters. HD sprites have too many colors for the 32-color swap.

Stages:
- Parallax layers are stretched to the widest layer and flattened into
  `000_00.png`. Animated layers use their first frame, and `x-` layers are skipped.
- The ground under the floor line is fitted to the 20 rows the engine keeps below
  the fighters. The sky is extended to at least 260 rows.
