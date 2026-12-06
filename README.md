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

Platforms
---------

- [Nintendo Switch (homebrew)](docs/SWITCH.md)
- [Web (WebAssembly)](docs/WASM.md) — play online: https://humbertodias.github.io/hamoopi/
- [Mega Drive / Genesis (SGDK + Docker)](docs/GENESIS.md). Tagged releases package the `HAMOOPI.bin` ROM in `HAMOOPI-genesis-Release.zip`. [GitHub Releases](https://github.com/humbertodias/hamoopi/releases)
- [Super Nintendo (PVSnesLib + Docker)](docs/SNES.md). Tagged releases package the `HAMOOPI.sfc` ROM in `HAMOOPI-snes-Release.zip`.

On Genesis and SNES, confirm both fighters, then choose the stage with **Left / Right** and **Start**. While the other player is still choosing, unlock a fighter with **Down** on Genesis or **Select** on SNES. After a match, press **Start** for a rematch or **Up + Start** to return to character select.

### Match settings

Desktop, Switch, WebAssembly, Genesis, and SNES share the settings for round count, time, and starting health and special meter for each player. Desktop, Switch, and WebAssembly read the `CONFIG` table in `SETUP.lua`. Genesis and SNES use cartridge SRAM. On either console, Player 1 opens the settings with **Up + Start** before either fighter is confirmed.

The defaults are three rounds, 99 seconds, 1000 health and zero special meter. A rematch reapplies these starting settings. Between rounds of the same match, health refills and special meter carries over. Display, audio, and controller bindings are configured by each platform.

The [Lua catalog](docs/CATALOG.md) defines match defaults and selects the fighters and stages. SDL builds read it at startup. The Genesis and SNES builds use it to generate the roster, art and match defaults that go into each ROM.

Use [the match settings tool](tools/match-settings/README.md) to import and export settings between `SETUP.lua` and Genesis or SNES SRAM saves. It is built with the desktop game and included in the Linux, Steam Deck, macOS and Windows release ZIPs.

### Build with Docker

Run these commands from the repository root with Docker running.

| Platform | Command | Main output | Build image |
| --- | --- | --- | --- |
| Nintendo Switch | `make -C switch compile` | `build-switch/HAMOOPI.nro` | [Dockerfile.switch](switch/Dockerfile.switch) |
| Web (WebAssembly) | `make -C wasm compile` | `build-wasm/HAMOOPI.html` | [Dockerfile.wasm](wasm/Dockerfile.wasm) |
| Mega Drive / Genesis | `make -C genesis compile` | `genesis/out/rom.bin` | [Dockerfile.genesis](genesis/Dockerfile.genesis) |
| Super Nintendo | `make -C snes compile` | `snes/out/HAMOOPI.sfc` | [Dockerfile.snes](snes/Dockerfile.snes) |
