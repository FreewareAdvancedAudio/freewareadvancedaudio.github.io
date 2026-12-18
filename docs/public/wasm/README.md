# FAAC & FAAD WebAssembly In-Browser Engine

This directory contains the WebAssembly compilation output and background Web Worker scripts for the in-browser interactive audio converter component (`<WasmConverter />`).

## Directory Contents

- `faac.js` / `faac.wasm`: Emscripten WebAssembly compilation output of `libfaac` and `mp4write`.
- `faad.js` / `faad.wasm`: Emscripten WebAssembly compilation output of `libfaad` and the `libfaam` demuxer.
- `scripts/wasm-api.c` (compiled into the FAAC module): C converter module that owns encoder setup, buffers, MP4 configuration, gapless metadata, and finalization. JavaScript uses opaque sessions and scalar values instead of FAAC or MP4 structs.
- `scripts/wasm-decoder.c` (compiled into the FAAD module): C decoder module that owns demuxing, decoder setup, gapless trimming, and frame decoding.
- `faac-worker.js`: Dedicated Web Worker script that offloads frame-by-frame AAC audio encoding and MP4 container creation from the main browser UI thread.
- `faad-worker.js`: Dedicated Web Worker script that offloads AAC decoding (via `libfaam` demuxing and `libfaad`) from the main browser UI thread.

## License & Copyright

- **WebAssembly Component & Worker Code (`faac-worker.js`)**: Licensed under the **GNU Affero General Public License v3.0 (AGPL-3.0)**.
- **FAAC Library (`libfaac`)**: Licensed under the **GNU Lesser General Public License v2.1+ (LGPL v2.1+)**.
- **Website & Documentation Content**: Licensed under the **Creative Commons Attribution-ShareAlike 4.0 International (CC-BY-SA 4.0)**.
