Nintendo Switch (homebrew)
==========================

The Switch uses `src/backend/switch/platform_switch.c` to implement the SDL host hooks. The desktop implementation lives in `src/backend/sdl/platform_host_default.c`.

## Build

With Docker running, build from the repository root.

```bash
make -C switch compile
```

The [Makefile](../switch/Makefile) builds the devkitPro image and runs the build inside it. The output goes to `build-switch/`. `HAMOOPI.nro` contains `data/` and `SETUP.lua` in RomFS. The build also generates `HAMOOPI.nacp` with the application metadata.

The default build type is `Release`. To select `Debug` and limit the build to two parallel jobs, run the following command.

```bash
make -C switch compile CMAKE_BUILD_TYPE=Debug JOBS=2
```

## GitHub Actions

The [CD workflow](../.github/workflows/cd.yml) runs `make -C switch compile JOBS=2` and uploads `HAMOOPI-switch-<build-type>.zip`. Tagged releases include the ZIP.
