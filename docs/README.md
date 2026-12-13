# Spectral Synth Engine

**Professional Virtual Synthesizer — GPLv3-compliant port of Vital's DSP core**

A high-fidelity spectral wavetable synthesizer engine derived from the official [Vital](https://github.com/mtytel/vital) source code (commit `636ca0e`, main branch). This project preserves Vital's sonic character, modulation architecture, and preset compatibility while providing a clean, documented, and extensible C++ DSP core.

---

## ✨ Features

| Category | Details |
|----------|---------|
| **Oscillators** | 3× Spectral Wavetable Oscillators with phase distortion, unison (up to 16 voices), spectral morph, stack multipliers, 7 ms wavetable fade |
| **Filters** | 2× Multi-model filters (Analog, Dirty, Ladder, Digital, Diode, Formant, Comb, Phaser) + FX filter |
| **Envelopes** | 6× ADHDSR envelopes with power curves, delay/hold stages |
| **LFOs** | 8× LFOs + 4× Random LFOs (Perlin, Sample & Hold, Sine, Lorenz) with sync, fade, stereo |
| **Modulation** | 64-slot modulation matrix with bipolar/stereo/power/bypass per slot |
| **Effects** | Chorus, Compressor (multiband), Delay, Distortion, EQ, Filter FX, Flanger, Phaser, Reverb — reorderable chain |
| **Polyphony** | Up to 32 voices + 1 sub, configurable voice priority/stealing |
| **MIDI/MPE** | Full MIDI 1.0 + MPE support, pitch/mod wheels, pitch bend range |
| **Presets** | Full `.vital` JSON preset compatibility (factory presets not redistributed) |
| **Oversampling** | 1×, 2×, 4×, 8× with polyphase decimation |

---

## 📁 Project Structure

```
spectral/
├── core/                 # Standalone C++ DSP engine (no JUCE)
│   ├── include/          # Public headers
│   ├── src/              # Implementation
│   └── CMakeLists.txt
├── upstream_ref/         # Reference build of original Vital DSP
│   ├── shim/             # Minimal JUCE shim (JuceHeader.h, tuning.h)
│   ├── test_harness.cpp  # Headless audio render test
│   └── CMakeLists.txt
├── tools/                # Build/analysis tools
│   ├── extract_parameters.py   # Parameter table → JSON
│   ├── preset_analyzer.py      # .vital preset validator
│   └── audio_compare.py        # A/B audio comparison
├── params/
│   └── vital_parameters.json   # Extracted parameter definitions (794 params)
├── docs/                 # Documentation (this folder)
├── tests/                # Unit/integration tests
├── benchmarks/           # Performance benchmarks
└── CMakeLists.txt        # Root build config
```

---

## 🚀 Quick Start

### Prerequisites
- **Windows 10/11** (Linux/macOS supported via CMake)
- **MinGW-w64 GCC 16.2+** (via `winget install BrechtSanders.WinLibs.POSIX.UCRT`)
- **CMake 4.4+** (via `winget install Kitware.CMake`)
- **Ninja** (via `winget install Ninja-build.Ninja`)
- **Python 3.12+** with `numpy`, `scipy` (for tools)

### Build Reference Vital DSP (Validation)
```bash
cd spectral/upstream_ref
cmake -G Ninja -B build -DCMAKE_CXX_COMPILER="C:/path/to/g++.exe" .
cmake --build build --config Release
./build/test_harness.exe
# Output: test_ref.wav (1s @ 44.1kHz, saw wave @ A4)
```

### Build Spectral Engine
```bash
cd spectral
cmake -G Ninja -B build -DCMAKE_CXX_COMPILER="C:/path/to/g++.exe" .
cmake --build build --config Release
```

### Run Parameter Extractor
```bash
python tools/extract_parameters.py
# Output: params/vital_parameters.json
```

### Validate a Preset
```bash
python tools/preset_analyzer.py path/to/preset.vital
# Output: JSON report with active modules, modulations, warnings
```

---

## 📚 Documentation

| Document | Description |
|----------|-------------|
| [SOURCE_CODE_AUDIT.md](SOURCE_CODE_AUDIT.md) | Complete audit of Vital source code, file-by-file classification |
| [ARCHITECTURE.md](ARCHITECTURE.md) | System architecture, data flow, module relationships |
| [DSP_ANALYSIS.md](DSP_ANALYSIS.md) | Deep dive into oscillator, filter, envelope, LFO algorithms |
| [PRESET_FORMAT.md](PRESET_FORMAT.md) | `.vital` JSON schema, version migrations, base64 payloads |
| [LICENSE_COMPLIANCE.md](LICENSE_COMPLIANCE.md) | GPLv3 analysis, proprietary license options, clean-room alternatives |
| [BUILD_GUIDE.md](BUILD_GUIDE.md) | Step-by-step build instructions for all platforms |
| [TESTING.md](TESTING.md) | Testing methodology, A/B comparison, regression suite |
| [ROADMAP.md](ROADMAP.md) | Development phases, milestones, future features |
| [CHANGELOG.md](CHANGELOG.md) | Version history |
| [COMPATIBILITY.md](COMPATIBILITY.md) | Preset compatibility matrix, known limitations |

---

## ⚖️ License

This project is a **derivative work of Vital** (GPLv3). 

- **Vital Source**: Copyright (c) 2013-2019 Matt Tytel — [GPLv3](https://www.gnu.org/licenses/gpl-3.0.html)
- **Spectral Synth Engine**: Licensed under GPv3 (or later) — see [LICENSE_COMPLIANCE.md](LICENSE_COMPLIANCE.md) for details

### Important Restrictions (per Vital's GPLv3 + trademark policy)
- ❌ Cannot use names "Vital", "Vital Audio", "Tytel", "Matt Tytel"
- ❌ Cannot connect to `vital.audio` web services
- ❌ Cannot redistribute factory presets (create your own)
- ✅ Can use, modify, distribute DSP code under GPLv3
- ✅ Can build commercial products with proprietary license from `licensing@vital.audio`

---

## 🔬 Validation Status

| Component | Status | Notes |
|-----------|--------|-------|
| Reference DSP build | ✅ Working | Headless, renders `test_ref.wav` |
| Parameter extraction | ✅ Complete | 794 params with metadata + string lookups |
| Oscillator DSP | ✅ Analyzed | Phase distortion, unison, spectral morph documented |
| Filter DSP | ✅ Analyzed | 8 models, SVF/diode/ladder/formant/comb/phaser |
| Preset format | ✅ Documented | JSON schema, version migration logic |
| License audit | ✅ Complete | GPLv3 compliance path documented |

---

## 🗺️ Roadmap (Current Phase)

**Phase 5: Engine Implementation** — In Progress
- [ ] Oscillator module (wavetable, phase distortion, unison)
- [ ] Filter module (8 models + FX filter)
- [ ] Envelope/LFO/Random LFO modules
- [ ] Modulation matrix (64 slots)
- [ ] Voice handler (polyphony, stealing)
- [ ] Effect chain (9 effects, reorderable)
- [ ] MIDI/MPE handling
- [ ] Preset load/save (`.vital` JSON)

**Phase 6: Validation & Delivery**
- [ ] A/B audio comparison vs reference
- [ ] Performance benchmarks
- [ ] Documentation finalization

---

## 🤝 Contributing

This is a research/educational project. For production use:
1. Obtain proprietary license from `licensing@vital.audio` for commercial distribution
2. Or build clean-room implementation from documented algorithms in `DSP_ANALYSIS.md`

---

## 📖 References

- **Vital Repository**: https://github.com/mtytel/vital
- **Vital Website**: https://vital.audio
- **GPLv3 License**: https://www.gnu.org/licenses/gpl-3.0.html
- **KISS FFT**: https://github.com/mborgerding/kissfft (BSD-3-Clause)