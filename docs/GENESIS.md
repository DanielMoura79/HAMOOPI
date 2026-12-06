# Mega Drive / Genesis

The Genesis port uses SGDK 2.11. Its [platform backend](../src/backend/genesis/platform_genesis.c) maps controller input, synchronizes rendering with VBlank and plays PCM sound effects. Genesis and SNES share [fighter and stage selection, match rules and combat simulation](../src/core/combat). The [presentation layer](../src/presentation) supplies screen positioning, impact animation and round announcement logic.

## Build and run

With Docker running, build from the repository root.

```sh
make -C genesis compile
```

[Dockerfile.genesis](../genesis/Dockerfile.genesis) uses a Linux amd64 image. The container converts the game assets and compiles the ROM to `genesis/out/rom.bin`. Tagged releases distribute the ROM as `HAMOOPI.bin` inside `HAMOOPI-genesis-Release.zip`.

Open the ROM in a Mega Drive emulator or run it with RetroArch.

```sh
make -C genesis run
```

Set `RETROARCH` and `CORE` to your RetroArch executable and installed core if needed. Configure both ports as **MD Joypad 6 Button** in Genesis Plus GX to enable all six attacks. The macOS Makefile defaults request that controller type on both ports when using Genesis Plus GX. Use `make -C genesis clean` to remove generated files.

## Controls

In character select, use **Left / Right** and confirm with **Start** or an attack button. **Down** unlocks a fighter while the other player is still choosing. With one controller, confirm player one's fighter first, then use the same controller to choose player two's fighter. Once both fighters are confirmed, choose the stage with **Left / Right** and **Start**. A fresh **Start** press skips the versus countdown.

| Input | Action |
| --- | --- |
| D-pad | Move, jump, crouch and block by holding away |
| A / B / C | Light / medium / heavy punch |
| X / Y / Z | Light / medium / heavy kick |
| Start + Down during a match | Cycle the debug panels |
| Start after the match | Rematch with the same fighters and stage |
| Up + Start after the match | Return to character select |

Matches are local two-player and run for up to three rounds. The HUD shows health, round wins, special stock and held inputs for both players.

## Debug panels

Press **Start + Down** on either controller to cycle through status, collision boxes, input history and frame data, then return to the regular HUD. The status panel reports presented FPS and simulation steps per second separately. The frame data panel shows startup, active and recovery durations.
