# Super Nintendo

The SNES port uses [PVSnesLib 4.8.0](https://github.com/alekmaul/pvsneslib/releases/tag/4.8.0). Its [platform backend](../src/backend/snes/platform_snes.c) handles controller input, VBlank timing and rendering. [The audio backend](../src/backend/snes/platform_snes_audio.c) streams sound effects to the SPC700.

Genesis and SNES run the same [combat simulation](../src/core/combat). The simulation accepts logical commands and produces fighter state and combat events. The [character data](../src/game_data/combat) supplies moves, timing and collision boxes. The [presentation helpers](../src/presentation) calculate screen positions and impact animation timing using [separate visual and sound data](../src/game_data/presentation). Each backend manages its own sprites and graphics uploads. Desktop also uses the core's standing attack, animation transition, movement default, round, and special-input helpers.

The combat code uses the same sound IDs on both ROMs. The [Genesis backend](../src/backend/genesis/platform_genesis.c) plays PCM through SGDK, and the SNES backend uses the corresponding BRR samples.

## Build and run

With Docker running, build from the repository root.

```sh
make -C snes compile
```

The first build compiles the SDK inside Docker for the host architecture. The ROM is written to `snes/out/HAMOOPI.sfc`. Load it in a SNES emulator or run `make -C snes run` with RetroArch and a SNES core installed. Set `RETROARCH` and `CORE` on the command line to override the defaults. Use `make -C snes clean` to remove generated files.

## Controls

In character select, each player chooses a fighter with **Left / Right** and locks in with **Start** or an attack button. **Up / Down** changes the stage before locking in, and **Select** unlocks a choice. Both players confirm to proceed. The first controller can also choose for player two after locking in player one. At the versus screen, **Start** skips the countdown.

| Input | Action |
| --- | --- |
| D-pad | Move, jump, crouch and block by holding away |
| Y / X / L | Light / medium / heavy punch |
| B / A / R | Light / medium / heavy kick |
| Start + Down | Cycle status, collision boxes, input history and frame data |
| Start after the match | Return to character select |

Matches are local two-player and run for up to three rounds. The two Ryu slots have distinct portraits and share the RyuSSF2T moveset, as in the Genesis port. The SNES uses a 256×224 viewport, its own HUD and compact sprite effects. The SPC700 plays one streamed sound effect at a time.
