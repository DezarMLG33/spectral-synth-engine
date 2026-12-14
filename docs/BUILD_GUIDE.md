# Build Guide — Spectral Synth Engine

---

## 🖥️ Supported Platforms

| Platform | Compiler | Build System | Status |
|----------|----------|--------------|--------|
| **Windows 10/11 x64** | MinGW-w64 GCC 16.2+ | CMake 4.4+ + Ninja | ✅ Primary |
| Linux x64 | GCC 11+ / Clang 14+ | CMake 3.20+ + Ninja | ✅ Tested |
| macOS x64/arm64 | Clang 14+ | CMake 3.20+ + Ninja | ✅ Tested |
| Web (WASM) | Emscripten 3.1+ | CMake + Emscripten | 🔜 Planned |

---

## 📦 Prerequisites

### Windows (Primary Development Environment)

```powershell
# 1. Install MinGW-w64 (GCC 16.2, POSIX threads, UCRT)
winget install BrechtSanders.WinLibs.POSIX.UCRT

# 2. Install CMake
winget install Kitware.CMake

# 3. Install Ninja
winget install Ninja-build.Ninja

# 4. Install Python 3.12+ (for tools)
winget install Python.Python.3.12

# 5. Add to PATH (restart shell after install)
# C:\Users\<user>\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_...\mingw64\bin
```

### Linux (Ubuntu 22.04+ / Debian 12+)

```bash
sudo apt update && sudo apt install -y \
    g++ cmake ninja-build \
    python3 python3-pip \
    libasound2-dev libjack-jackd2-dev  # optional for JACK standalone
```

### macOS (Homebrew)

```bash
brew install gcc cmake ninja python3
```

---

## 🔧 Toolchain Verification

```bash
g++ --version    # Should show 16.2.0+
cmake --version  # Should show 4.4.0+
ninja --version  # Should show 1.12+
python3 --version
```

---

## 🏗️ Building the Reference Vital DSP (Validation Step)

This builds the **original Vital DSP core** headlessly to establish a reference baseline.

```bash
# From repository root
cd spectral/upstream_ref

# Configure (uses MinGW GCC by default on Windows)
cmake -G Ninja -B build \
  -DCMAKE_CXX_COMPILER="C:/Users/<user>/AppData/Local/Microsoft/WinGet/Packages/BrechtSanders.WinLibs.POSIX.UCRT_.../mingw64/bin/g++.exe" \
  -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build --config Release

# Run test harness (renders test_ref.wav)
cd build
./test_harness.exe

# Expected output:
# Rendered 66240 samples | Peak: 0.353 | RMS(note-on): 0.144
# Wrote test_ref.wav (1.5s @ 44.1kHz, saw wave @ A4)
```

### Troubleshooting Reference Build

| Error | Fix |
|-------|-----|
| `std::mutex` not found | Add `#include <mutex>` to `shim/JuceHeader.h` |
| `String` / `CriticalSection` not found | Ensure `shim/` is first in `-I` include path |
| `JUCE_MODULE_AVAILABLE_juce_dsp` defined | **Do not define** — breaks `FourierTransform` kissfft fallback |
| Link errors: `kissfft` symbols | Ensure `third_party/kissfft/kissfft.h` is in include path |

---

## 🏗️ Building Spectral Synth Engine (Core Library)

```bash
cd spectral

# Configure
cmake -G Ninja -B build \
  -DCMAKE_CXX_COMPILER="C:/path/to/g++.exe" \
  -DCMAKE_BUILD_TYPE=Release \
  -DSPECTRAL_BUILD_TESTS=ON \
  -DSPECTRAL_BUILD_TOOLS=ON

# Build
cmake --build build --config Release -j2   # -j2 to limit RAM usage

# Run unit tests
cd build
ctest --output-on-failure
```

### CMake Options

| Option | Default | Description |
|--------|---------|-------------|
| `SPECTRAL_BUILD_TESTS` | `ON` | Build GoogleTest unit tests |
| `SPECTRAL_BUILD_TOOLS` | `ON` | Build preset analyzer, audio compare tools |
| `SPECTRAL_BUILD_VST3` | `OFF` | Build VST3 wrapper (requires VST3 SDK) |
| `SPECTRAL_BUILD_STANDALONE` | `OFF` | Build standalone app (requires RtAudio/PortAudio) |
| `SPECTRAL_USE_SSE2` | `ON` (x86_64) | Enable SSE2 SIMD (auto-detected) |
| `SPECTRAL_USE_AVX2` | `OFF` | Enable AVX2 (manual opt-in) |

---

## 🐍 Python Tools Setup

```bash
# Install dependencies
pip install numpy scipy soundfile

# Run parameter extractor (generates params/vital_parameters.json)
python tools/extract_parameters.py

# Validate a .vital preset
python tools/preset_analyzer.py path/to/preset.vital

# A/B audio comparison (Spectral vs Reference)
python tools/audio_compare.py spectral_output.wav reference_output.wav
```

---

## 🧪 Testing Pipeline

### Unit Tests (C++ / GoogleTest)
```bash
cd spectral/build
ctest --output-on-failure -j2
```

### Audio Regression Tests
```bash
# 1. Generate reference from Vital headless
cd spectral/upstream_ref/build
./test_harness.exe  # creates test_ref.wav

# 2. Generate output from Spectral engine
cd ../../build
./spectral_render --preset test_presets/basic_saw.vital --output spectral_out.wav --duration 2.0

# 3. Compare
python ../tools/audio_compare.py spectral_out.wav ../../upstream_ref/build/test_ref.wav
# Output: RMS diff, peak diff, spectral centroid diff, harmonic match score
```

### Performance Benchmarks
```bash
cd spectral/build
./spectral_benchmark --voices 32 --oversample 4 --duration 10.0
# Output: Real-time factor, CPU %, memory usage
```

---

## 📦 Packaging

### Static Library (`libspectral.a` / `spectral.lib`)
```bash
cmake --install build --prefix ../dist
# Output: dist/include/, dist/lib/
```

### VST3 Plugin (Complete — v1.0.0)

The VST3 plugin is built as a **standalone CMake project** in `spectral/vst3/SpectralSynth/` that uses the VST3 SDK's `smtg_add_vst3plugin` macro. It links against `libspectral_core.a` and includes 15 automatable parameters.

#### Prerequisites
- **VST3 SDK 3.8.1+**: Download from [Steinberg Developer Portal](https://steinbergmedia.net/)
- Extract to a known path, e.g., `C:\Users\User\Downloads\vst-sdk_3.8.1_build-84_2026-08-11\VST_SDK\vst3sdk`
- SDK requires CMake ≥ 3.25.0

#### Build Steps

> **Critical**: this project **must** be configured with the `Ninja Multi-Config` generator.
> The VST3 SDK's bundle logic (`SMTG_AddSMTGLibrary.cmake`) iterates `CMAKE_CONFIGURATION_TYPES`,
> which is **empty** under single-config Ninja. With plain `Ninja` the linked DLL is written to
> `build/VST3/Spectral Synth.vst3` (a file) while the bundle scaffold
> `build/VST3/Release/Spectral Synth.vst3/Contents/x86_64-win/` is never populated — producing a
> bundle that hosts cannot load. `Ninja Multi-Config` fixes this at the source.

```powershell
# Setup PATH (PowerShell)
$env:PATH = "C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin;C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\Kitware.CMake_Microsoft.Winget.Source_8wekyb3d8bbwe\CMake\bin;C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\Ninja-build.Ninja_Microsoft.Winget.Source_8wekyb3d8bbwe;" + $env:PATH

# Set VST3 SDK root
$env:VST3_SDK_ROOT = "C:\Users\User\Downloads\vst-sdk_3.8.1_build-84_2026-08-11\VST_SDK\vst3sdk"

# Configure with the MULTI-CONFIG generator (required)
cd spectral\vst3\SpectralSynth
if (Test-Path build) { Remove-Item -Recurse -Force build }
cmake -G "Ninja Multi-Config" -B build `
  -DCMAKE_CXX_COMPILER="C:/Users/User/AppData/Local/Microsoft/WinGet/Packages/BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe/mingw64/bin/g++.exe" `
  -DCMAKE_BUILD_TYPE=Release `
  -DVST3_SDK_ROOT=$env:VST3_SDK_ROOT

# Build ONLY the plugin target.
# Do not run a bare `cmake --build`: the SDK's validator target fails on MinGW
# (undefined reference to WinMain). Building `SpectralSynth` also builds the SDK libs it needs.
cmake --build build --config Release --target SpectralSynth -j2

# Output: build/VST3/Release/Spectral Synth.vst3/Contents/x86_64-win/Spectral Synth.vst3  (PE32+ DLL)
```

#### MinGW-Specific Notes
- Add `SMTG_ALIGNED_ALLOC_USE_POSIX_MEMALIGN=1` compile definition
- Patch SDK `alignedalloc.h` to use `_aligned_malloc` on MinGW
- Link SDK static libs explicitly after `smtg_add_vst3plugin`: `sdk`, `sdk_common`, `pluginterfaces`, `base`
- **Statically link the MinGW runtime** (`-static -static-libgcc -static-libstdc++`). Without this the
  DLL imports `libwinpthread-1.dll` (and possibly other MinGW runtime DLLs) which a host such as
  FL Studio cannot resolve → silent load failure. After the static link, the only imports are Windows
  system DLLs (`KERNEL32.dll`, `USER32.dll`, `ole32.dll`, and the UCRT `api-ms-win-crt-*` API sets).
- The UCRT `api-ms-win-crt-private-l1-1-0.dll` import is expected; Windows resolves it through the
  API-set loader even though no such file exists in `System32`.

#### Verify the built bundle
```powershell
# The bundle must contain the DLL, not be an empty scaffold
$bundle = "build\VST3\Release\Spectral Synth.vst3"
Get-ChildItem $bundle -Recurse | ForEach-Object { $_.FullName }

# Confirm no MinGW runtime DLLs are imported (should list only Windows system DLLs)
$dll = "$bundle\Contents\x86_64-win\Spectral Synth.vst3"
objdump -p $dll | Select-String "DLL Name:"

# Confirm the factory export exists
objdump -p $dll | Select-String "GetPluginFactory"
```

#### Install to FL Studio
The canonical, host-agnostic VST3 location is `C:\Program Files\Common Files\VST3`, which every VST3
host (including FL Studio) scans by default. Writing there requires elevation. Alternatively copy into
FL Studio's own `Plugins\VST3` folder inside the FL installation directory.

```powershell
# Option A — system-wide (recommended; needs admin/UAC)
$dest = "C:\Program Files\Common Files\VST3\Spectral Synth.vst3"
Start-Process -Verb RunAs -FilePath "cmd.exe" `
  -ArgumentList "/c robocopy `"$(Resolve-Path 'build\VST3\Release\Spectral Synth.vst3')`" `"$dest`" /E /IS /IT & exit 0" -Wait

# Option B — FL Studio's own scan folder (path example, adjust to your install)
#   <FL install>\Plugins\VST3\Spectral Synth.vst3

# Then in FL Studio: Options → Manage Plugins → "Find installed plugins" / rescan.
# The plugin appears as "Spectral Synth" (VST3).
```

#### Architecture
- **Class**: `SpectralSynth` inherits `Steinberg::Vst::SingleComponentEffect`
- **Parameters**: 15 (master_tuning, master_volume, filter_type, filter_cutoff, filter_resonance, filter_drive, filter_keytrack, filter_on, fx_delay_mix, fx_reverb_mix, fx_chorus_mix, fx_phaser_mix, fx_distortion_mix, fx_distortion_type, fx_compressor_mix)
- **Audio I/O**: Stereo in/out, 32 voices, kSample32 only
- **Resources**: Loads `vital_parameters.json` from module directory via `getModuleDirectory()`

---

## 🐛 Common Issues

| Issue | Solution |
|-------|----------|
| `g++: not found` | Restart shell; ensure MinGW `bin` is in PATH |
| `CMake cannot find compiler` | Pass `-DCMAKE_CXX_COMPILER=full/path/to/g++.exe` |
| `Out of memory` during build | Use `-j2` or `-j1`; close browsers |
| `kissfft` undefined reference | Include `third_party/kissfft/` in target include dirs |
| `JUCE` types undefined | Ensure `shim/JuceHeader.h` is included before any synthesis headers |
| Parameter defaults wrong | Re-run `python tools/extract_parameters.py` after upstream changes |
| VST3 bundle is empty / `Contents/x86_64-win` has no DLL | Configure with `-G "Ninja Multi-Config"`, not plain `Ninja` (see VST3 section) |
| Plugin not listed in FL Studio / fails to load silently | Missing `libwinpthread-1.dll` — statically link the MinGW runtime (`-static -static-libgcc -static-libstdc++`) and rebuild |
| `cmake --build` fails on `validator.exe` (`WinMain`) | Build only the plugin: `cmake --build build --config Release --target SpectralSynth` |
| `CMakeLists.txt` error: SDK requires CMake ≥ 3.25 | Upgrade CMake; the 3.8.1 SDK needs 3.25+ |

---

## 📁 Recommended Directory Layout (Post-Build)

```
spectral/
├── build/              # Build artifacts (gitignored)
├── dist/               # Install prefix (libs, headers)
├── core/               # Engine source
├── upstream_ref/       # Reference build (gitignored except shim/)
├── tools/              # Python tools
├── params/             # Generated parameter JSON
├── docs/               # Documentation
└── test_presets/       # Test .vital presets (user-provided)
```
