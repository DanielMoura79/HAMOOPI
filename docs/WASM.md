Web (WebAssembly)
=================

Play online: https://humbertodias.github.io/hamoopi/

Emscripten build with Docker produces `HAMOOPI.html`, `.js`, `.wasm` and `.data` (`data/` and `SETUP.ini` preloaded) in `build-wasm/`.

```bash
docker build -f web/Dockerfile.wasm -t hamoopi-wasm .
docker run --rm -v "$PWD":/src -w /src hamoopi-wasm
```

Browsers do not load `.wasm`/`.data` from `file://`, so serve the folder over HTTP:

```bash
python3 -m http.server -d build-wasm 8080
# open http://localhost:8080/HAMOOPI.html
```

Settings changed in the game are kept in memory only and reset on reload. Audio starts after the first click or key press.
The [`pages.yml`](../.github/workflows/pages.yml) workflow builds the same image and deploys it to GitHub Pages on every push to `main`.
