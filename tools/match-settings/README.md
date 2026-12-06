# Transfer match settings

Use `hamoopi-match-settings` to copy the round count, timer and each player's starting health and special meter between a desktop `SETUP.ini` and a Genesis or SNES SRAM file. The tool uses the same settings codec and validation as the game.

## Build

From the repository root, use CMake and a C compiler.

```sh
cmake -S tools/match-settings -B build-match-settings
cmake --build build-match-settings
```

The executable is `build-match-settings/hamoopi-match-settings`. With a multi-configuration generator, look in its configuration directory, such as `build-match-settings/Debug/hamoopi-match-settings.exe`.

## Export from desktop to console

Close the game and the emulator before exchanging files so each loads the new values at startup.

```sh
build-match-settings/hamoopi-match-settings export genesis SETUP.ini HAMOOPI-genesis.srm
build-match-settings/hamoopi-match-settings export snes SETUP.ini HAMOOPI-snes.srm
```

Use your emulator's SRAM filename and location for the corresponding ROM. Export can create a save or update an existing one. It preserves bytes outside the settings record. Export to a new file if the existing save's settings area contains a corrupt or unknown record.

## Import from console to desktop

Save the settings from the console menu and let the emulator write the SRAM file. Pass the path to the existing desktop INI as the last argument.

```sh
build-match-settings/hamoopi-match-settings import genesis HAMOOPI-genesis.srm SETUP.ini
build-match-settings/hamoopi-match-settings import snes HAMOOPI-snes.srm SETUP.ini
```

Import updates the six match keys in `[CONFIG]` and preserves other settings, such as character lists, controls and video settings. A missing, corrupt or unsupported SRAM record causes the import to fail before the INI is replaced.

The tool supports raw SNES SRAM images of 2 KiB and Genesis images of 64 KiB with interleaved bytes or 32 KiB with packed bytes. An export to a new Genesis file uses the interleaved layout tested with Genesis Plus GX. An export to an existing valid save preserves its layout.
