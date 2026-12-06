# Lua content catalog

[`data/catalog.lua`](../data/catalog.lua) defines the match defaults, fighter roster and stage list. The SDL builds read and validate the catalog at startup. Restart the game after editing the file. The [shared validator](../data/catalog_schema.lua) reports invalid fields when loading the game or building either ROM.

## Match defaults and preferences

`match` contains `rounds`, `time` in seconds, and two-element `health` and `special` lists in player order. These defaults take effect on Desktop, Switch and WebAssembly at startup, and on Genesis and SNES after rebuilding the ROM. A saved value in `SETUP.lua` or SRAM takes precedence. The settings transfer tool also reads defaults from `data/catalog.lua` next to `SETUP.lua`.

## Fighters and stages

Add entries to `characters` or `stages` in the order you want them to appear. Each entry has a `folder` under `data/chars` or `data/backgrounds` and a display `name`.
The Lua file returns a table and can use local variables and functions to build it.

```lua
{ folder = "MyFighter", name = "My Fighter" }
{ folder = "MyStage", name = "My Stage" }
```

Fighter folders supply the existing sprites and `char.lua`, `special.lua` and `chbox.lua` data. `special.lua` defines command inputs and can use `AlternateCommand` for a second input sequence. Write its directions as positive numpad numbers and buttons as negative numbers separated by spaces. `"6 2 3 -7"` means forward, down, down-forward and any punch. Stage folders supply the backdrop and `config.lua`. The SDL selection screens support up to eight entries per list.

Each normal attack can set `Damage` (life points) and `HitPause` (simulation ticks) in its `char.lua` state. The shipped light, medium and heavy attacks use 50, 100 and 150 points with 15 ticks of pause. Omitting a field or setting it to zero selects its original default. The consoles read these fields from the selected fighter, including RyuHD when it shares RyuSSF2T's animation and collision data.

### Arena geometry

Set `floor_y`, `left_x`, `right_x`, `p1_x` and `p2_x` in each stage's `config.lua`. `ARENA` uses pixels relative to the top left of the desktop backdrop before scaling. `ROM_ARENA` uses pixels relative to the top left of the packed 512×224 console backdrop. The floor determines where fighters land and where their shadows appear. The horizontal bounds are inclusive, and the starting positions must satisfy `left_x <= p1_x < p2_x <= right_x`. The game uses these positions at the start of every round and rematch.

For example, Background1 uses `ARENA = { floor_y = 240, left_x = 30, right_x = 687, p1_x = 278, p2_x = 438 }` on Desktop and `ROM_ARENA = { floor_y = 204, left_x = 30, right_x = 482, p1_x = 176, p2_x = 336 }` on Genesis and SNES. Existing stages without geometry tables use the original defaults for their platform.

## Genesis and SNES

The ROM builds run Lua on the build host, then generate the C roster, settings and packed assets. Use `make -C genesis compile` or `make -C snes compile` to pick up changes. Docker supplies Lua 5.4. A local ROM build can select the executable with `LUA=lua5.4`.

- A console fighter has `rom = "tpl"` or `rom = "ryu"`. The `ryu` entries specify `portrait` or a unique C identifier starting with `portrait_` in `hud`. Both console screens use display names of up to 15 printable ASCII characters. The catalog can list up to three console fighters because Genesis uses one selection palette per fighter.
- `rom_profiles` defines the source fighter folder and packed states for each console combat profile. `RyuHD` uses its own portrait and shares the `RyuSSF2T` combat profile. The Ryu profile supplies the fireball sprites from state `701`. When a profile sets `tatsumaki` and has no state `710` sprites, the console packer builds the animation from existing poses and reads its settings from that folder.
- The ROMs use the fighter Lua files for animation timing, collision boxes and special-move commands, damage, movement and projectile settings. They use the first hitbox and hurtbox per frame.
- A stage with `rom = true` supplies a `ROM` table in its own `config.lua`. It defines a unique C `symbol` named `stage` or starting with `stage_`, Genesis map coordinates `map_x` and `map_y`, SNES text coordinates `snes_x` and `snes_y`, and source `crop_x` and `crop_y`. The packer crops a 512×224 image after applying optional `width` and `height`. Use the optional `palette` field to select `night` or `guile` processing.

An entry without `rom` is available in SDL builds. Console content changes take effect after rebuilding the ROM. Player preferences remain in the same SRAM format.

## Configuration files

`SETUP.lua`, the fighter files and each stage's `config.lua` return tables of named sections. For example, a player preference can be written as `return { CONFIG = { rounds = 5 } }`. The editor and the settings transfer tool save the evaluated tables with the changed values.
