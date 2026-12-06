Web (WebAssembly)
=================

Play online: https://humbertodias.github.io/hamoopi/

## Build

With Docker running, build from the repository root.

```bash
make -C wasm compile
```

The [Makefile](../wasm/Makefile) builds the Emscripten image and produces `HAMOOPI.html`, `HAMOOPI.js`, `HAMOOPI.wasm` and `HAMOOPI.data` in `build-wasm/`. `HAMOOPI.data` contains the preloaded `data/` and `SETUP.ini`. The default build type is `Release`. Set `CMAKE_BUILD_TYPE=Debug` to select a debug build or `JOBS=2` to limit parallel jobs.

## Run locally

Serve `build-wasm/` over HTTP so the browser can load the WebAssembly module and its data.

```bash
python3 -m http.server -d build-wasm 8080
# open http://localhost:8080/HAMOOPI.html
```

Settings changed in the game are kept in memory only and reset on reload. Audio starts after the first click or key press.

## GitHub Pages

The [Pages workflow](../.github/workflows/pages.yml) runs `make -C wasm compile`, publishes `HAMOOPI.html` as `index.html`, and includes the other three files alongside it. It runs on pushes to `main` or `master` and supports manual runs.
