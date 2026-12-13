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

### VST3 (Future)
```bash
# Requires VST3 SDK from Steinberg
cmake -G Ninja -B build -DSPECTRAL_BUILD_VST3=ON -DVST3_SDK_ROOT=/path/to/VST3_SDK
cmake --build build --config Release
# Output: build/SpectralSynth.vst3/
```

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
