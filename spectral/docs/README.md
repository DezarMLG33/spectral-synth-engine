# Spectral Synth Engine

**Professional virtual synthesizer derived from Vital's GPLv3 codebase** — maximum sonic fidelity, preset compatibility, complete modulation system, filters, effects, MIDI, polyphony, standalone app with future VST3 support.

## Overview

Spectral Synth Engine is a faithful, GPLv3-compatible derivative of [Vital](https://vital.audio/) (commit `636ca0e`), rebuilt as a modular C++17 DSP library (`libspectral_core.a`) with:

- **Zero-JUCE core**: Pure C++17 SIMD (SSE2/SSE4.1) using raw `__m128`/`__m128i` (`poly_float`/`poly_int`)
- **Headless reference build**: `test_harness.exe` produces bit-identical output to Vital's reference (`test_ref.wav`)
- **52 passing tests**: Oscillator, filter, effects, voice, wavetable, modulation, I/O
- **Complete documentation**: 11 mandated docs covering architecture, DSP, presets, licensing, build, testing, roadmap

## Project Structure

```
spectral/
├── core/                    # Core DSP library (no JUCE)
│   ├── include/spectral/    # Public headers
│   ├── src/                 # Implementation
│   ├── tests/               # 52 unit/integration tests
│   └── build/               # CMake/Ninja build output
├── docs/                    # Mandatory documentation (11 files)
├── params/                  # Vital parameter mapping (vital_parameters.json)
├── tools/                   # Parameter extraction, verification, audio comparison
├── upstream_ref/            # Vital reference build artifacts
└── vital-upstream/          # Vital source (git submodule, HEAD 636ca0e)
```

## Core Modules (Phase 7 Complete)

| Module | File | Status | Tests |
|--------|------|--------|-------|
| **Oscillator** | `synth_oscillator.h/.cpp`, `wavetable.h/.cpp` | ✅ | 12 |
| **Voice Filter** | `digital_svf.h/.cpp`, `synth_filter.h/.cpp` | ✅ | 8 |
| **Formant Filter** | `formant_filter.h/.cpp`, `formant_manager.h/.cpp` | ✅ | 3 |
| **Sallen-Key Filter** | `sallen_key.h/.cpp` | ✅ | 2 |
| **Comb Filter** | `comb_filter.h/.cpp` | ✅ | 2 |
| **Chorus** | `chorus.h/.cpp` | ✅ | 3 |
| **Flanger** | `flanger.h/.cpp` | ✅ | 3 |
| **Phaser** | `phaser.h/.cpp` | ✅ | 3 |
| **EQ** | `eq.h/.cpp` | ✅ | 3 |
| **Reverb** | `reverb.h/.cpp` | ✅ | 4 |

## Build Requirements

- **Compiler**: MinGW-w64 GCC 16.2 (WinLibs UCRT)
- **Build System**: CMake 4.4.4 + Ninja
- **Standard**: C++17
- **SIMD**: `-msse2 -msse4.1`
- **Tests**: `-O2 -fno-fast-math`

```powershell
# Setup PATH (PowerShell)
$env:PATH = "C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin;C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\Kitware.CMake_Microsoft.Winget.Source_8wekyb3d8bbwe\CMake\bin;C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\Ninja-build.Ninja_Microsoft.Winget.Source_8wekyb3d8bbwe;" + $env:PATH

# Build
cd spectral\core
cmake --build build -j2

# Test (52/52 must pass)
ctest --test-dir build --output-on-failure -j4
```

## License

**GPLv3** — Faithful derivative of Vital (GPLv3). See [`LICENSE_COMPLIANCE.md`](LICENSE_COMPLIANCE.md) for:
- Copyright preservation strategy
- Trademark avoidance (no "Vital", "Vital Audio", "Tytel", "Matt Tytel")
- No vital.audio web services
- No factory preset redistribution
- Alternative licensing analysis (proprietary, clean-room)

## Documentation Index

| File | Purpose |
|------|---------|
| [`SOURCE_CODE_AUDIT.md`](SOURCE_CODE_AUDIT.md) | Vital source inventory, module mapping, porting status |
| [`ARCHITECTURE.md`](ARCHITECTURE.md) | Module graph, data flow, SIMD design, thread model |
| [`DSP_ANALYSIS.md`](DSP_ANALYSIS.md) | Mathematical analysis of each DSP module |
| [`PRESET_FORMAT.md`](PRESET_FORMAT.md) | `.vital`/`.vitalbank` specification, compatibility matrix |
| [`COMPATIBILITY.md`](COMPATIBILITY.md) | Preset/audio fidelity test results vs. Vital reference |
| [`LICENSE_COMPLIANCE.md`](LICENSE_COMPLIANCE.md) | GPLv3 compliance, trademark, redistribution rules |
| [`BUILD_GUIDE.md`](BUILD_GUIDE.md) | Toolchain, CMake, Ninja, test harness, CI |
| [`TESTING.md`](TESTING.md) | Test taxonomy, reference audio comparison, CI gates |
| [`ROADMAP.md`](ROADMAP.md) | Phase 7.5–10: Delay, Distortion, Compressor, VST3, standalone |
| [`CHANGELOG.md`](CHANGELOG.md) | Versioned changes per phase |

## Reserved Assets (Phase 8 Only)

- `808_Cowbell.vital` — Single preset reference
- `Lucy Blake 001.vitalbank` — Preset bank reference

**Do not analyze, process, or redistribute these files before Phase 8.**

## Current Phase: 7.5 Complete → Next: Phase 7.6 (Delay)

See [`ROADMAP.md`](ROADMAP.md) for detailed phase breakdown.