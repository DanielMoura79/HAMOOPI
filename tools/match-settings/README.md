# Transfer match settings

Use `hamoopi-match-settings` to copy the round count, timer and each player's starting health and special meter between a desktop `SETUP.lua` and a Genesis or SNES SRAM file. The tool uses the same settings codec and validation as the game.

## Get the converter

The desktop release ZIPs for Linux, Steam Deck, macOS and Windows include the converter and this guide (`MATCH-SETTINGS.md`) alongside the game. A regular desktop build puts the converter next to `HAMOOPI` in the build directory.

To build just the converter, use CMake and a C compiler from the repository root.

```sh
cmake -S tools/match-settings -B build-match-settings
cmake --build build-match-settings
```

This standalone build puts the executable in `build-match-settings/`. With a multi-configuration generator, look in its configuration directory, such as `build-match-settings/Debug/`.

The examples below run from the extracted desktop ZIP. Use the path to the executable if you built it from source. On Windows, run `.\hamoopi-match-settings.exe` in PowerShell.

## Export from desktop to console

Close the game and the emulator before exchanging files so each loads the new values at startup.

```sh
./hamoopi-match-settings export genesis SETUP.lua HAMOOPI-genesis.srm
./hamoopi-match-settings export snes SETUP.lua HAMOOPI-snes.srm
```

Use your emulator's SRAM filename and location for the corresponding ROM. Export can create a save or update an existing one. It preserves bytes outside the settings record. Export to a new file if the existing save's settings area contains a corrupt or unknown record.

For match fields absent from `SETUP.lua`, export uses the defaults in `data/catalog.lua` beside the preferences file. For a standalone preferences file, it uses the game's built-in defaults.

## Import from console to desktop

Save the settings from the console menu and let the emulator write the SRAM file. Pass the path to the existing desktop Lua preferences file as the last argument.

```sh
./hamoopi-match-settings import genesis HAMOOPI-genesis.srm SETUP.lua
./hamoopi-match-settings import snes HAMOOPI-snes.srm SETUP.lua
```

Import updates the six match keys in the `CONFIG` table and preserves other settings, such as controls and video settings. The tool saves the evaluated table as Lua. A missing, corrupt or unsupported SRAM record causes the import to fail before the Lua file is replaced.

The tool supports raw SNES SRAM images of 2 KiB and Genesis images of 64 KiB with interleaved bytes or 32 KiB with packed bytes. An export to a new Genesis file uses the interleaved layout tested with Genesis Plus GX. An export to an existing valid save preserves its layout.
