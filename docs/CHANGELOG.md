# Changelog — Spectral Synth Engine

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [Unreleased] — Development (Phase 5)

### Added
- **Documentation** (`docs/`):
  - `README.md` — Project overview, quick start, architecture summary
  - `SOURCE_CODE_AUDIT.md` — Complete Vital source audit, Class A–E reusability classification
  - `ARCHITECTURE.md` — System architecture, processor graph, SIMD data flow, voice/global chains
  - `DSP_ANALYSIS.md` — Deep algorithm analysis: oscillators, 8 filter models, envelopes, LFOs, effects, oversampling
  - `PRESET_FORMAT.md` — `.vital` JSON schema, version migration, base64 payloads, loading flow
  - `LICENSE_COMPLIANCE.md` — GPLv3 obligations, trademark restrictions, third-party licenses, commercial paths
  - `BUILD_GUIDE.md` — Toolchain setup, reference build, engine build, testing pipeline
  - `TESTING.md` — A/B comparison methodology, test matrix, CI checks
  - `ROADMAP.md` — Phased development plan, milestones, risk register
  - `COMPATIBILITY.md` — Preset/parameter/host/platform compatibility matrix
  - `CHANGELOG.md` — This file

- **Tools** (`tools/`):
  - `extract_parameters.py` — Parses `synth_parameters.cpp` + `synth_strings.h` → `params/vital_parameters.json` (794 expanded params with metadata, string lookups, module counts)
  - `verify_params.py` — Validates extracted JSON
  - `debug_filter.py` — Regex debugging for parameter extraction
  - `check_filter.py` — Raw filter parameter list inspection

- **Reference Build** (`spectral/upstream_ref/`):
  - Minimal JUCE shim: `JuceHeader.h` (std namespace aliases, `CriticalSection`, `String`, `MemoryBlock`, leak macros), `tuning.h` (12-TET default)
  - `test_harness.cpp` — Headless render: initializes `SoundEngine`, loads Saw waveframe, pre-processes 1s silence, triggers A4 (MIDI 69), renders 1.5s, writes `test_ref.wav`
  - CMake config for MinGW-w64 + Ninja
  - **Verified working**: Compiles clean, outputs 44.1 kHz stereo WAV (RMS 0.144, peaks at 440/880/1320/1760/2200 Hz)

- **Parameters** (`params/`):
  - `vital_parameters.json` — 95 base + 6 group lists → 794 expanded parameters with full `ValueDetails` metadata, string lookups (30+), module counts

### Fixed
- **Parameter Extractor Regex**: Handle C++ expressions in min/max/default (`kNumFilterModels - 1.0`, `Distortion::kMinDrive`, `vital::utils::factorial(vital::kNumEffects) - 1`) via constant substitution + `eval()`.
- **String Lookup Matching**: Fixed regex to accept `strings::kFilterStyleNames` (no `&` prefix) and `nullptr`.
- **Shim Headers**: Added `<mutex>`, reordered `MidiMessage`/`MidiKeyboardState` to resolve forward declaration order.
- **Include Paths**: `shim/` must precede `src/` to override `tuning.h`.

### Removed
- None (all new project)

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
