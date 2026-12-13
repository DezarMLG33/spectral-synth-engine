# Source Code Audit — Vital Upstream

**Repository**: `https://github.com/mtytel/vital`  
**Branch**: `main`  
**Commit**: `636ca0e`  
**Total Files**: 3,069 (178 MB)  
**License**: GNU General Public License v3.0 (GPLv3)  

---

## 📊 Executive Summary

Vital's codebase is cleanly separated between:
1. **Synthesis DSP Core (`src/synthesis/`)** — **Zero `juce::` dependencies!** Only uses two JUCE leak-detector macros (`JUCE_LEAK_DETECTOR`, `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`), which are easily shimmed.
2. **Common Utilities (`src/common/`)** — Parameter tables, preset serialization (`load_save.cpp`), FFT wrapper (`fourier_transform.h`), tuning (`tuning.h`), line generator (`line_generator.cpp`). Uses JUCE for file I/O, base64, and `String`.
3. **Interface / UI (`src/interface/`)** — Heavy JUCE + OpenGL + custom look-and-feel. Not reusable without JUCE.
4. **Plugin / Standalone (`src/plugin/`, `src/standalone/`)** — JUCE AudioProcessor / AudioAppComponent wrappers.

---

## 🏷️ Component Reusability Classification (A–E)

| Class | Meaning | Criteria |
|-------|---------|----------|
| **A** | Direct Reuse | Compiles headless as-is with minimal shim (`JuceHeader.h`) |
| **B** | Minor Adaptation | Needs small changes (e.g., remove JUCE `File`/`String`, replace with `std::`) |
| **C** | Reference / Port | Useful algorithms, but tightly coupled to JUCE or build system |
| **D** | Replace / Reimplement | Heavy JUCE/OpenGL/OS-specific code; replace with modern alternative |
| **E** | Exclude | Proprietary assets, web auth, branding, factory presets |

---

## 📁 Directory-by-Directory Breakdown

### 1. `src/synthesis/` — DSP Core (Class A)
**Status**: **100% reusable without JUCE** (confirmed by headless MinGW-w64 build!)

| Subdirectory | Files | Class | Notes |
|--------------|-------|-------|-------|
| `framework/` | `common.h`, `processor.h/cpp`, `processor_router.h/cpp`, `synth_module.h/cpp`, `voice_handler.h/cpp`, `poly_values.h`, `matrix.h`, `circular_queue.h`, `feedback.h/cpp`, `operators.h/cpp`, `utils.h/cpp`, `value.h/cpp`, `note_handler.h` | **A** | SIMD 4-lane SSE2 (`poly_float`/`poly_int`), audio graph contract (`kMaxBufferSize=128`, `kMaxOversample=8`) |
| `producers/` | `synth_oscillator.h/cpp`, `spectral_morph.h`, `sample_source.h/cpp` | **A** | Wavetable oscillator, phase distortion, unison (up to 16), spectral morph, sample player |
| `lookups/` | `wavetable.h/cpp`, `wave_frame.h/cpp`, `lookup_table.h`, `memory.h` | **A** | 2048-sample frames (`kWaveformBits=11`), frequency amplitude tables (`kNumHarmonics=1025`) |
| `filters/` | `synth_filter.h/cpp`, `digital_svf.h/cpp`, `diode_filter.h/cpp`, `dirty_filter.h/cpp`, `ladder_filter.h/cpp`, `sallen_key_filter.h/cpp`, `comb_filter.h/cpp`, `formant_filter.h/cpp`, `phaser_filter.h/cpp`, `one_pole_filter.h`, `linkwitz_riley_filter.h/cpp`, `dc_filter.h/cpp`, `decimator.h/cpp`, `upsampler.h/cpp`, `iir_halfband_decimator.h/cpp`, `formant_manager.h/cpp`, `vocal_tract.h/cpp` | **A** | Complete filter suite (8 models + decimators/upsamplers/SVF/Linkwitz-Riley) |
| `modulators/` | `envelope.h/cpp`, `trigger_random.h/cpp`, `synth_lfo.h/cpp`, `random_lfo.h/cpp`, `line_map.h/cpp` | **A** | ADHDSR envelopes, LFOs (point-based + sync), Perlin/S&H/Sine/Lorenz random LFOs |
| `effects/` | `compressor.h/cpp`, `delay.h/cpp`, `distortion.h/cpp`, `phaser.h/cpp`, `reverb.h/cpp` | **A** | Multiband compressor, stereo/ping-pong delay, distortion (6 modes), phaser, reverb |
| `modules/` | `synth_voice_handler.h/cpp`, `producers_module.h/cpp`, `oscillator_module.h/cpp`, `sample_module.h/cpp`, `filters_module.h/cpp`, `filter_module.h/cpp`, `comb_module.h/cpp`, `formant_module.h/cpp`, `envelope_module.h/cpp`, `lfo_module.h/cpp`, `random_lfo_module.h/cpp`, `modulation_connection_processor.h/cpp`, `reorderable_effect_chain.h/cpp`, `chorus_module.h/cpp`, `compressor_module.h/cpp`, `delay_module.h/cpp`, `distortion_module.h/cpp`, `equalizer_module.h/cpp`, `flanger_module.h/cpp`, `phaser_module.h/cpp`, `reverb_module.h/cpp` | **A** | High-level synth module wrappers connecting controls, modulators, and DSP processors |
| `synth_engine/` | `sound_engine.h/cpp` | **A** | Top-level engine: `voice_handler_ -> effect_chain_ -> output_total_ -> decimator_ -> StereoEncoder -> SmoothVolume -> PeakMeter/Clamp` |
| `utilities/` | `smooth_value.h/cpp`, `legato_filter.h/cpp`, `peak_meter.h/cpp`, `portamento_slope.h/cpp`, `value_switch.h/cpp` | **A** | Smoothing, portamento, legato, peak metering |

**Finding**: `src/synthesis/` has **0** calls to `juce::` classes! Only uses `JUCE_LEAK_DETECTOR` and `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` macros.

---

### 2. `src/common/` — Shared Infrastructure (Class A/B)

| File | Class | Dependencies | Notes |
|------|-------|--------------|-------|
| `synth_constants.h` | **A** | `<string>` | Module counts, enums (`FilterModel`, `Effect`, `SourceDestination`) |
| `synth_parameters.h/cpp` | **A** | `common.h`, `synth_strings.h` | Complete 794-parameter table, `ValueDetails`, group expansion |
| `synth_types.h/cpp` | **A** | `common.h` | Modulation connection types, `ModulationConnectionBank` |
| `line_generator.h/cpp` | **A** | `common.h`, `json` | Point/curve generator for LFOs and envelopes |
| `fourier_transform.h` | **A** | `kissfft.h` | Falls back to `kissfft` when `JUCE_MODULE_AVAILABLE_juce_dsp` undefined |
| `wavetable/*` | **B** | `json`, `Base64` | WavetableCreator, modifiers (wave source, file source, phase/spectral/slew/wavefolder modifiers) |
| `load_save.h/cpp` | **B** | `juce::File`, `juce::String`, `juce::Base64`, `nlohmann::json` | `.vital` preset JSON serialization + version migrations (0.2.0..0.9.0) |
| `tuning.h/cpp` | **B** | `juce::String`, `juce::File` | Microtuning (.scl/.kbm/.tun). Easily shimmed to 12-TET default |
| `synth_base.h/cpp` | **C** | `juce::MidiManager`, `SoundEngine` | State management, MIDI learn, audio thread locking |
| `midi_manager.h/cpp` | **C** | `juce::MidiBuffer`, `juce::MidiMessage` | MIDI CC, pitch bend, MPE parsing |
| `startup.h/cpp` | **D** | `juce::File` | App initialization, folder creation |
| `authentication.h/cpp` | **E** | `firebase`, `vital.audio` | **Exclude** — web auth / licensing check |

---

### 3. `src/interface/` — UI & Graphics (Class D)
**Class D (Replace/Reimplement)**:
- Built on JUCE + OpenGL (`OpenGlComponent`, `OpenGlImageComponent`, `SynthGuiInterface`)
- Contains `synth_strings.h` (**Class A** — pure C++ string lookup arrays, zero JUCE dependency!)
- Contains `fonts/`, `shaders/`, `editor_components/`, `editor_sections/`, `wavetable/`

**Strategy**: Extract `synth_strings.h` (already Class A), replace OpenGL GUI with modern cross-platform UI (e.g., Web UI via WebSocket/WASM or ImGui/JUCE-free native).

---

### 4. `src/plugin/` & `src/standalone/` — Host Wrappers (Class C/D)
- `synth_plugin.cpp`: Shows exact `SoundEngine` usage (`setSampleRate`, `setOversampleAmount`, `process`, MIDI handling) — **Class C** (reference for host integration)
- `standalone/main.cpp`: JUCE `JUCEApplication` wrapper — **Class D**
- `headless/main.cpp`: Shows headless rendering loop (`pre-process`, `correctToTime`, `noteOn/Off`, `process`) — **Class C** (key reference!)

---

### 5. `third_party/` — External Libraries
| Library | Path | License | Status |
|---------|------|---------|--------|
| **kissfft** | `third_party/kissfft/` | BSD-3-Clause | **Class A** — Used directly in headless build |
| **nlohmann/json** | `third_party/json/` | MIT | **Class A** — Used for `.vital` preset JSON parsing |
| **JUCE** | `third_party/JUCE/` | GPLv3 / Commercial | **Class D** — Replaced by minimal shim for DSP core |
| **concurrentqueue** | `third_party/concurrentqueue/` | BSD / BSL | **Class A** — Lock-free queue (header-only) |
| **firebase_cpp_sdk** | `third_party/firebase/` | Apache-2.0 | **Class E** — Exclude (auth only) |

---

### 6. `presets/` & `assets/` (Class E)
- **Exclude**: Bundled factory presets, branding logos, Vital-specific icons cannot be redistributed under Vital's license/trademark rules.

---

## 🔧 Build System Audit (`vital-upstream`)

Vital ships:
- `Builds/VisualStudio2019/` (Projucer-generated `.sln`/`.vcxproj`)
- `Builds/LinuxMakefile/` (`Makefile`)
- `Builds/MacOSX/` (Xcode project)

**Why upstream full app cannot compile in current environment**:
- Environment has MinGW-w64 GCC 16.2 + CMake + Ninja (no MSVC / Windows 10 SDK)
- Projucer VS2019 project requires MSVC + Windows SDK + JUCE Win32/Direct2D/WASAPI headers
- Available RAM (~1 GB free) would OOM compiling full JUCE + OpenGL GUI

**Headless DSP Core Build Workaround (Verified ✅)**:
- Compile `src/unity_build/synthesis.cpp` + `line_generator.cpp` + `synth_parameters.cpp` + `synth_types.cpp` directly with `g++ -std=c++14 -O2 -msse2`
- Minimal shim (`JuceHeader.h` + `tuning.h`) provides required types (`String`, `CriticalSection`, `MemoryBlock`, `Tuning`, `JUCE_LEAK_DETECTOR`)
- **Result**: Compiles cleanly into `test_harness.exe`, renders valid 44.1 kHz stereo audio (`test_ref.wav`, RMS = 0.144, peak harmonics at 440, 880, 1320, 1760, 2200 Hz).

---

## 📋 Unity Build Structure (`src/unity_build/`)
Vital uses unity builds to speed up compilation and simplify dependencies:
- `synthesis.cpp`: Includes all `src/synthesis/**/*.cpp`
- `common.cpp`: Includes all `src/common/**/*.cpp` (Note: pulls in `load_save.cpp` and `authentication.cpp` which depend on JUCE/Firebase)
- `interface.cpp`: Includes all `src/interface/**/*.cpp`

**Key Insight**: Including `synthesis.cpp` + `line_generator.cpp` + `synth_parameters.cpp` + `synth_types.cpp` cleanly isolates the entire DSP engine without pulling in JUCE GUI, auth, or file I/O!
