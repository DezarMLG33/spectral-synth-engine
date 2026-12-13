# Changelog — Spectral Synth Engine

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [Unreleased] — Security Patches

### Fixed
- **Security H1**: Path traversal in preset file loading (`preset_loader.cpp`) — reject paths containing `..`
- **Security H2**: Path traversal in WAV output path (`spectral_render.cpp`) — reject paths containing `..`
- **Security H3**: Oversized JSON rejection in preset loader (`preset_loader.cpp`) — 10 MB max to prevent OOM/DoS
- **Security M1**: NaN / Inf parameter validation in `applySettings` (`preset_loader.cpp`) — reject non-finite float values
- **Security M3**: SIMD alignment fix in CLI renderer (`spectral_render.cpp`) — `alignas(16)` on stack buffer for `_mm_store_ps`

### Security
- Added path traversal guards to preset input and WAV output paths
- Added JSON size limit to prevent memory exhaustion attacks
- Added finite-value validation for all preset parameters
- Fixed SIMD stack buffer alignment to prevent alignment fault crashes

---

## [Unreleased] — Development (Post-v1.0)

### Added
- None yet — v1.0 is the current stable release

### Changed
- None

### Fixed
- None

---

## [0.1.0] — 2026-12-13 (Phase 8 Complete)

### Added
- **Core DSP Engine**: Complete oscillator (wavetable, unison, phase distortion, spectral morph, stack multipliers), 8 filter models (Digital SVF, Ladder, Diode, Dirty, Analog, Sallen-Key, Comb, Formant), envelopes (ADHDSR), LFOs (standard + random), modulation matrix
- **Effects**: Chorus, Flanger, Phaser, EQ, Reverb, Delay, Distortion (6 modes), Compressor (single-band + multiband with Linkwitz-Riley crossovers)
- **Vocal Tract**: Physical modelling of vocal tract with formant resonators, vowel morphing (A/E/I/O/U), tract length, nasal coupling, lip rounding
- **Preset Loader**: `.vital` JSON parsing, base64 PCM16 sample decode, version migration, parameter/modulation/wavetable/LFO/sample application
- **CLI Renderer** (`spectral_render`): Load presets, trigger MIDI notes, render to WAV (16-bit PCM stereo)
- **C API** (`c_api.h/cpp`): Stable C interface + C++ RAII wrapper (`Engine` class) for integration from other languages
- **Benchmark** (`spectral_benchmark`): Performance measurement at 44.1/48/96 kHz with 1×/2×/4×/8× oversampling
- **Test preset**: `spectral/core/tests/test_preset_simple.vital` for loader validation

### Changed
- `linkwitz_riley_filter.h/cpp`: Rewritten to match Vital's `Processor` interface (4th-order crossover for multiband compressor)
- `preset_loader.cpp`: Completed stubs (`migratePreset`, `applyWavetables`, `applyLFOs`)
- `sound_engine.h`: Added `getSampleRate()` method
- `CMakeLists.txt`: Added `vocal_tract.cpp`, `modulation_matrix.cpp`, `c_api.cpp`, `spectral_render`, `spectral_benchmark` targets

### Fixed
- `vocal_tract.h`: Fixed `kNumSections`/`kNumFormants` enum/constant conflicts, added missing `a0` member to `FormantResonator`
- `compressor.cpp`: Fixed `poly_cmp_gt` → `poly_gt`, fixed `Processor` interface compliance (`clone`, `processWithInput`, `reset`, `numInputs`, `numOutputs`, `input`, `output`)

### Removed
- None

### Performance
- **RTF**: 0.02x at 44.1 kHz 1× (48× real-time), 0.16x at 44.1 kHz 8×, 0.01x at 96 kHz 1×
- **Tests**: 52/52 passing

---

## [0.0.0] — 2026-12-01 (Project Initialization)

### Added
- Initial project structure:
  ```
  spectral/
  ├── core/           # Engine source (empty)
  ├── upstream_ref/   # Reference build files
  ├── tools/          # Python analysis tools
  ├── params/         # Generated parameter JSON
  ├── docs/           # Documentation
  ├── tests/          # Unit/integration tests (empty)
  └── benchmarks/     # Performance tests (empty)
  ```
- Cloned `vital-upstream` (shallow, main branch, commit `636ca0e`)
- Installed build toolchain: MinGW-w64 GCC 16.2, CMake 4.4.4, Ninja
- Confirmed Vital GPLv3 license + trademark restrictions

---

## 📋 Release Template (for future versions)

## [X.Y.Z] — YYYY-MM-DD

### Added
- New features

### Changed
- Changes to existing functionality

### Deprecated
- Soon-to-be-removed features

### Removed
- Removed features

### Fixed
- Bug fixes

### Security
- Vulnerability fixes

---

## 🔖 Version Policy

| Version | Meaning |
|---------|---------|
| **MAJOR** | Breaking API/ABI changes, preset format incompatibility |
| **MINOR** | New features, modules, backward-compatible |
| **PATCH** | Bug fixes, performance, documentation only |

Pre-1.0 versions (`0.Y.Z`) may have breaking changes at any MINOR version.
