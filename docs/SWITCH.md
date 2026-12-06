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

You can also build with [`switch/Dockerfile.switch`](../switch/Dockerfile.switch) from the repository root.

```bash
docker build -f switch/Dockerfile.switch -t hamoopi-switch .
docker run --rm -v "$PWD":/src hamoopi-switch
```

CI builds Switch via the `build-switch` job.
