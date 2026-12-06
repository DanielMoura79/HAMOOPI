# Super Nintendo

The SNES port uses [PVSnesLib 4.8.0](https://github.com/alekmaul/pvsneslib/releases/tag/4.8.0). Its [platform backend](../src/backend/snes/platform_snes.c) handles controller input, VBlank timing and rendering. [The audio backend](../src/backend/snes/platform_snes_audio.c) streams sound effects to the SPC700.

Genesis and SNES share [fighter and stage selection, match rules, and combat simulation](../src/core/combat). The simulation accepts logical commands and produces fighter state and combat events. The [character data](../src/game_data/combat) supplies moves, timing and collision boxes. The [presentation helpers](../src/presentation) calculate screen positions, impact timing, and round announcements. Both consoles use the same artwork for the versus emblem and match announcements, with dimensions adapted to each screen.

The combat code uses the same sound IDs on both ROMs. The [Genesis backend](../src/backend/genesis/platform_genesis.c) plays PCM through SGDK, and the SNES backend uses the corresponding BRR samples.

## Build and run

With Docker running, build from the repository root.

```sh
make -C snes compile
```

The first build compiles the SDK for the host architecture using [Dockerfile.snes](../snes/Dockerfile.snes). The ROM is written to `snes/out/HAMOOPI.sfc`. Load it in a SNES emulator or run `make -C snes run` with RetroArch and a SNES core installed. Set `RETROARCH` and `CORE` on the command line to override the defaults. Use `make -C snes clean` to remove generated files.

The ROM build reads the [shared Lua catalog](CATALOG.md) and the Lua files for fighters and stages. Rebuild the ROM to apply content edits.

## Controls

In character select, each player chooses a fighter with **Left / Right** and locks in with **Start** or an attack button. **Select** unlocks a choice while the other player is still choosing. The first controller can also choose for player two after locking in player one. Once both fighters are confirmed, use **Left / Right** and **Start** to pick a stage. At the versus screen, **Start** skips the countdown.

| Input | Action |
| --- | --- |
| D-pad | Move, jump, crouch and block by holding away |
| Y / X / L | Light / medium / heavy punch |
| B / A / R | Light / medium / heavy kick |
| Start + Down | Cycle status, collision boxes, input history and frame data |
| Start after the match | Rematch |
| Select or Up + Start after the match | Return to character select |

Matches are local two-player and default to three rounds. The two Ryu slots have distinct portraits and share the RyuSSF2T moveset. The 256×224 HUD shows special stock and live controller input. The SNES uses compact sprite effects and the SPC700 plays one streamed sound effect at a time.

## Match settings

Before either fighter is confirmed, press **Up + Start** on Player 1's controller. Use **Up / Down** to pick a setting and **Left / Right** to change it. The menu supports 1–5 rounds, 10–99 seconds, and starting health and special meter for both players.

Press **Start** to save to cartridge SRAM or **B** to cancel. In an emulator, persistence follows the emulator's save RAM support. The game uses the [shared defaults](../README.md#match-settings) when the save is missing, corrupt, or uses an unsupported version.

Use the [match settings tool](../tools/match-settings/README.md) to transfer values between the desktop's `SETUP.lua` and a SNES SRAM file.
