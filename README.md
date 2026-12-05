[![CD](https://github.com/humbertodias/hamoopi/actions/workflows/cd.yml/badge.svg)](https://github.com/humbertodias/hamoopi/actions/workflows/cd.yml)
[![Pages](https://github.com/humbertodias/hamoopi/actions/workflows/pages.yml/badge.svg)](https://github.com/humbertodias/hamoopi/actions/workflows/pages.yml)
[![Ask DeepWiki](https://img.shields.io/badge/Ask-DeepWiki-blue?logo=bookstack)](https://deepwiki.com/humbertodias/hamoopi)
![GitHub all releases](https://img.shields.io/github/downloads/humbertodias/hamoopi/total)

# HAMOOPI
 Free Fighting Game Engine

ENGLISH
-------

**HAMOOPI** is an Open Source Fighting game made in C/SDL. Its name is an acronym for **Half-Moon Punch**, a very Brazilian and particular way of referring to the movement of releasing a hadouken, classic movement and emblem of fighting games. This is a Brazilian engine, which is in an ALPHA and EXPERIMENTAL phase of development. This is free software, under the GPL v2 license.

Please read the documents in the [docs](docs) folder for more information on how the engine works.


PTBR
----

**HAMOOPI** é um jogo de Luta Open Source feito em C/SDL. Seu nome é um acrônimo de **Half-Moon Punch** ou **Meia Lua Soco**, uma maneira muito brasileira e particular de se referir ao movimento de soltar um hadouken, movimento clássico e emblemático dos jogos de luta. Esta é uma Engine Brasileira, que está em fase ALPHA e EXPERIMENTAL de desenvolvimento. Este é um software livre, sob a licença GPL v2.

Por favor leia os documentos da pasta [docs](docs) para maiores informações sobre o funcionamento da engine.

Nintendo Switch (homebrew)
--------------------------

Cross-build with Docker (`devkitpro/devkita64`) produces `HAMOOPI.nro` with RomFS (`data/`, `SETUP.ini`).
Target-specific code lives in `src/backend/platform_switch.c` (hooks in `platform_host.h`); desktop uses `platform_host_default.c`.

```bash
docker run --rm -v "$PWD":/src -w /src devkitpro/devkita64:latest bash -lc '
  cmake -B build-switch -G "Unix Makefiles" \
    -DCMAKE_BUILD_TYPE=Release \
    -DNINTENDO_SWITCH=ON \
    -DCMAKE_TOOLCHAIN_FILE=cmake/DevkitA64Libnx.cmake &&
  cmake --build build-switch --parallel
'
```

Or use [`Dockerfile.switch`](Dockerfile.switch). CI builds Switch on every push via the `build-switch` job.

Web (WebAssembly)
-----------------

Play online: https://humbertodias.github.io/hamoopi/

Emscripten build with Docker produces `HAMOOPI.html`, `.js`, `.wasm` and `.data` (`data/` and `SETUP.ini` preloaded) in `build-wasm/`.

```bash
docker build -f Dockerfile.wasm -t hamoopi-wasm .
docker run --rm -v "$PWD":/src -w /src hamoopi-wasm
```

Browsers do not load `.wasm`/`.data` from `file://`, so serve the folder over HTTP:

```bash
python3 -m http.server -d build-wasm 8080
# open http://localhost:8080/HAMOOPI.html
```

Settings changed in the game are kept in memory only and reset on reload. Audio starts after the first click or key press.
The [`pages.yml`](.github/workflows/pages.yml) workflow builds the same image and deploys it to GitHub Pages on every push to `main`.
