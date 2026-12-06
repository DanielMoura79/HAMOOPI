Nintendo Switch (homebrew)
==========================

Cross-build with Docker (`devkitpro/devkita64`) produces `HAMOOPI.nro` with RomFS (`data/`, `SETUP.ini`).
The Switch uses `src/backend/switch/platform_switch.c` to implement the SDL host hooks. The desktop implementation lives in `src/backend/sdl/platform_host_default.c`.

```bash
docker run --rm -v "$PWD":/src -w /src devkitpro/devkita64:latest bash -lc '
  cmake -B build-switch -G "Unix Makefiles" \
    -DCMAKE_BUILD_TYPE=Release \
    -DNINTENDO_SWITCH=ON \
    -DCMAKE_TOOLCHAIN_FILE=cmake/DevkitA64Libnx.cmake &&
  cmake --build build-switch --parallel
'
```

Or use [`Dockerfile.switch`](../Dockerfile.switch). CI builds Switch on every push via the `build-switch` job.
