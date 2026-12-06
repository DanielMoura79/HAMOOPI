# Super Nintendo

The SNES port uses [PVSnesLib 4.8.0](https://github.com/alekmaul/pvsneslib/releases/tag/4.8.0) and shares the fighter states, collision boxes and special-move input with the Genesis port.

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
