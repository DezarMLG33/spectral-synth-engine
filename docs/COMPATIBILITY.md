# Compatibility Matrix — Spectral Synth Engine

---

## 🎹 Preset Compatibility

| Feature | Vital | Spectral | Notes |
|---------|-------|----------|-------|
| `.vital` JSON parsing | ✅ | ✅ | Plain `json::parse()` |
| `synth_version` migration | 0.2.0 → 0.9.0 | ✅ | Ported `LoadSave::updateFromOldVersion` |
| Base parameters (95) | ✅ | ✅ | All mapped via `vital_parameters.json` |
| Env 1–6 (9 params each) | ✅ | ✅ | `env_N_` prefix |
| LFO 1–8 (8 params each) | ✅ | ✅ | `lfo_N_` prefix |
| Random LFO 1–4 (3 params each) | ✅ | ✅ | `random_N_` prefix |
| Filter 1–2 (20 params each) | ✅ | ✅ | `filter_N_` prefix |
| FX Filter (20 params) | ✅ | ✅ | `filter_fx_` prefix |
| Osc 1–3 (29 params each) | ✅ | ✅ | `osc_N_` prefix |
| Mod 1–64 (5 params each) | ✅ | ✅ | `modulation_N_` prefix |
| Macros 1–4 | ✅ | ✅ | `macro_control_1..4` |
| Sample (PCM16 base64) | ✅ | ✅ | `sample.data` |
| Wavetables (3 × frames) | ✅ | ✅ | `wavetables[N].frames[].data` |
| LFO curves (8 × points) | ✅ | ✅ | `lfos[N].points` |
| Modulation connections | ✅ | ✅ | `modulations[]` array |

### Known Limitations
| Limitation | Workaround |
|------------|------------|
| Factory presets not redistributable | User must provide their own `.vital` files |
| Custom wavetable modifiers (wavefolder, spectral, etc.) | Core frame data supported; modifier stack reimplementation in progress |
| Advanced MPE (slide/lift/zone) | Basic MPE (per-note pitch/pressure) implemented; full zone support TBD |

---

## 🎛️ Parameter Mapping Accuracy

| Category | Vital Params | Spectral Params | Match |
|----------|--------------|-----------------|-------|
| Global | 95 | 95 | 100% |
| Envelopes | 54 | 54 | 100% |
| LFOs | 64 | 64 | 100% |
| Random LFOs | 12 | 12 | 100% |
| Filters | 40 | 40 | 100% |
| FX Filter | 20 | 20 | 100% |
| Oscillators | 87 | 87 | 100% |
| Modulations | 320 | 320 | 100% |
| **Total** | **692** | **692** | **100%** |

*Note: Total expanded = 794 including some duplicates; base unique = 692*

---

## 🖥️ Host / Platform Compatibility

| Host Format | Vital | Spectral | Status |
|-------------|-------|----------|--------|
| Standalone (JUCE) | ✅ | ⏳ | CLI renderer first; GUI later |
| VST3 | ✅ | ⏳ | Requires Steinberg SDK |
| VST2 | ✅ (deprecated) | ❌ | Not planned (deprecated) |
| AU / AUv3 | ✅ (macOS) | ⏳ | macOS-only |
| CLAP | ❌ | 🔜 | Modern, open standard |
| LV2 | ❌ | ❌ | Linux-only, low priority |
| AAX | ✅ (Pro Tools) | ❌ | Requires Avid SDK |

### Operating Systems
| OS | Vital | Spectral | Notes |
|----|-------|----------|-------|
| Windows 10/11 x64 | ✅ | ✅ | Primary dev target (MinGW) |
| Linux x64 | ✅ | ✅ | GCC/Clang + ALSA/JACK |
| macOS 11+ (Intel/ARM) | ✅ | ✅ | Clang + CoreAudio |
| Windows ARM64 | ❌ | 🔜 | MinGW ARM64 experimental |
| iOS / iPadOS | ✅ (AUv3) | ⏳ | Requires Apple Developer Program |
| Android | ❌ | ❌ | Not planned |

---

## 🎵 Audio Feature Parity

| Feature | Vital | Spectral | Delta |
|---------|-------|----------|-------|
| Wavetable Oscillators (3) | ✅ | 🔄 | Porting `SynthOscillator` |
| Phase Distortion (9 types) | ✅ | 🔄 | Math verified in `DSP_ANALYSIS.md` |
| Spectral Morph (10 types) | ✅ | 🔄 | Header-only `spectral_morph.h` |
| Unison (1–16 voices) | ✅ | 🔄 | Stack multipliers included |
| 8 Filter Models | ✅ | 🔄 | All in `synthesis/filters/` |
| ADHDSR Envelopes (6) | ✅ | 🔄 | Power curves + delay/hold |
| LFOs (8) + Random (4) | ✅ | 🔄 | Sync, fade, stereo, keytrack |
| Mod Matrix (64 slots) | ✅ | 🔄 | Bipolar, stereo, power, line_mapping |
| Effects (9, reorderable) | ✅ | 🔄 | Chorus, Comp, Delay, Dist, EQ, FX Filter, Flanger, Phaser, Reverb |
| Oversampling (1–8×) | ✅ | 🔄 | Polyphase half-band decimation |
| Stereo Encoding (Spread/Rotate) | ✅ | 🔄 | `StereoEncoder` |
| MIDI 1.0 + MPE | ✅ | 🔄 | `MidiManager` logic ported |

---

## 📊 Version Compatibility Testing

| Test Preset Source | Vital Version | Spectral Status |
|--------------------|---------------|-----------------|
| `test_presets/basic_saw.vital` (synthetic) | 0.9.0 | ✅ Planned |
| User preset (provided) | 0.9.x | ⏳ First compatibility test |
| User preset (provided) | 0.8.x | ⏳ Migration test |
| User preset (provided) | 0.7.x | ⏳ Migration test |
| User preset (provided) | 0.5.x | ⏳ Major migration test |

---

## 🔧 Developer Notes for Compatibility

1. **Parameter Values**: All values stored/loaded in **native units** (not display units). `ValueDetails` scaling applied only for UI.
2. **Modulation Sources**: Use exact strings from `vital_parameters.json` (e.g., `"env_1"`, `"lfo_3"`, `"macro_control_2"`).
3. **Wavetable Frames**: 2048 samples, PCM16 little-endian, base64. FFT amplitude table auto-generated on load (1025 harmonics).
4. **Sample Data**: PCM16 little-endian interleaved, base64. Convert to float on load.
5. **Version Migration**: Always run `updateFromOldVersion` logic; never assume `synth_version` is current.
