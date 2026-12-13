# Spectral Synth WebAssembly Demo

A browser-based demo of the Spectral Synth Engine compiled to WebAssembly.

## Build Requirements

The WASM demo requires the **Emscripten SDK**, which is not included in this repository.

### Setup

1. Install Emscripten SDK:
   https://emscripten.org/docs/getting_started/downloads.html

2. Activate the SDK:
   ```bash
   source ./emsdk_env.sh   # Linux/macOS
   ./emsdk_env.bat         # Windows
   ```

3. Build:
   ```bash
   cmake -S spectral/wasm -B build/wasm \
     -DCMAKE_TOOLCHAIN_FILE=<emsdk>/cmake/Modules/Platform/Emscripten.cmake \
     -DCMAKE_BUILD_TYPE=Release
   cmake --build build/wasm -j2
   ```

4. Serve the output (requires a local web server due to WASM + SharedArrayBuffer):
   ```bash
   python3 -m http.server 8080 --directory build/wasm
   ```

5. Open: http://localhost:8080

## Controls

- **Mouse/Keyboard**: Play notes using the on-screen keyboard or your computer keyboard (Z-X-C-V-B-N-M and Q-W-E-R-T-Y-U-I-O-P rows)
- **Preset Select**: Choose from 13 original presets
- **Volume**: Adjust master volume
- **Oversampling**: 1×, 2×, 4×, or 8× (higher = better quality, more CPU)

## Notes

- The WASM module exposes `init_spectral`, `render_spectral`, `note_on`, `note_off`, `set_parameter`, `get_parameter`, `load_preset`, `set_oversample`, and `get_active_voices`
- Audio is rendered via Web Audio API ScriptProcessorNode
- Presets are preloaded via Emscripten's `--preload-file` option
