# Changelog — Spectral Synth Engine

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [1.0.0] — 2026-12-14

### Added
- **VST3 Plugin**: Complete `SingleComponentEffect` wrapper (`spectral/vst3/SpectralSynth/`) with 15 automatable parameters
- **FL Studio Integration**: Bundle installs to the standard `C:\Program Files\Common Files\VST3\` scan location
- **Parameter Automation**: Master tuning/volume, filter (type, cutoff, resonance, drive, keytrack, on/off), effects (delay, reverb, chorus, phaser, distortion, compressor mix + type)
- **Module-Relative Resource Loading**: `getModuleDirectory()` loads `vital_parameters.json` without hardcoded paths
- **MinGW-w64 Build Support**: Aligned alloc workaround, SDK libs linked explicitly

### Changed
- **Security Patches** (from commit `73cf563`): 5 fixes (H1, H2, H3, M1, M3) — path traversal, JSON size limit, NaN/Inf validation, SIMD alignment
- **VST3 SDK Integration**: Uses `smtg_add_vst3plugin` macro with SDK 3.8.1, `add_subdirectory` approach
- **Factory Registration**: Valid FUIDs via `BEGIN_FACTORY`/`DEF_CLASS2` macros in `module.cpp`

### Fixed
- **VST3 API Compliance**: `ParamID` enum base type, `setBusArrangements` signature, `getParamNormalized` return type, `getComponentState` override removed, string handling with `UString`, `ProcessContext` member names, MIDI event fields
- **VST3 Bundle Generation**: Configure with `Ninja Multi-Config` so the SDK populates `Contents/x86_64-win/` (single-config Ninja left the bundle empty)
- **VST3 Runtime Dependencies**: Statically link the MinGW runtime so the DLL no longer imports `libwinpthread-1.dll` (missing on FL Studio hosts)
- **VST3 Parameter Flush**: `process()` succeeds with no audio buffers / zero samples and supports mono output
- **VST3 Category**: Declare `Instrument|Synth` (was the invalid `Fx|Synth`), so hosts load the plugin as a generator instead of an effect
- **Verified**: Official VST3 SDK validator reports **47 tests passed, 0 failed** against the installed bundle

### Security
- Path traversal guards on preset input and WAV output paths
- JSON size limit (10 MB) to prevent memory exhaustion
- Finite-value validation for all preset parameters
- SIMD stack buffer alignment (`alignas(16)`) to prevent alignment faults

---

## [Unreleased] — Development (Post-v1.0)

### Added
- **Native VST3 Editor**: Pure Win32/GDI+ editor view (`SpectralEditor.h/.cpp`, `SpectralCanvas.h/.cpp`) — 760×460 fixed size, violet/green theme
  - Layout: 6 cards (Oscillator 1, Filter 1, Envelope 1, Reverb, Master, Engine info) with 15 interactive widgets
  - Knobs: 270° arc from 135°, vertical drag, double-click reset, wheel fine-step, green indicator dot
  - Toggles: click flips On/Off with LED indicator
  - Wavetable choice: left/right arrow zones cycle through 6 waves (Sin, Sat Sin, Tri, Sq, Pulse, Saw)
  - Host automation sync: parameter changes from host repaint editor (throttled 12-block); editor changes call `setParamNormalized` + `performEdit` so automation lanes record correctly
- **GDI+ Runtime Dependency**: Added `gdiplus`, `gdi32`, `user32` to link libraries
- **Parameter-to-Parameter Object Sync**: Audio-thread automation updates the controller-side `Parameter` objects so the editor reflects host-driven changes

### Changed
- **SingleComponentEffect::createView override**: Returns `SpectralEditor` instance (refcount 1) instead of nullptr
- **setParamNormalized**: Now calls base implementation to keep `Parameter` objects in sync, then updates engine and notifies editor
- **SpectralSynth destructor**: Clears editor back-reference to prevent use-after-free

### Fixed
- **Empty editor window in FL Studio**: `createView` now returns a valid `IPlugView` implementation
- **GDI+ font allocation**: Fonts cached per-canvas instead of recreated each paint
- **Double-click during drag**: Cancels the drag gesture before committing the reset value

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
