# Roadmap — Spectral Synth Engine

**Current Phase**: 7/6 — Filter Integration Complete; Moving to Modulation & Effects  
**Last Updated**: 2026-12-11

---

## 📅 Phase Timeline

| Phase | Name | Status | Target |
|-------|------|--------|--------|
| 1 | Environment Inspection | ✅ Done | 2026-12-01 |
| 2 | Clone Vital Repo | ✅ Done | 2026-12-01 |
| 3 | License Audit | ✅ Done | 2026-12-01 |
| 4 | Code Analysis | ✅ Done | 2026-12-07 |
| 5 | Engine Implementation | ✅ Done | 2026-12-10 |
| 6 | Filter Integration | ✅ Done | 2026-12-11 |
| 7 | Modulation & Effects | 🔄 **In Progress** | 2027-Q1 |
| 8 | Validation & Delivery | ⏳ Pending | 2027-Q2 |

---

## ✅ Phase 4 — Code Analysis (Complete)

| Deliverable | Status |
|-------------|--------|
| `SOURCE_CODE_AUDIT.md` | ✅ |
| `ARCHITECTURE.md` | ✅ |
| `DSP_ANALYSIS.md` | ✅ |
| `PRESET_FORMAT.md` | ✅ |
| `LICENSE_COMPLIANCE.md` | ✅ |
| `BUILD_GUIDE.md` | ✅ |
| `params/vital_parameters.json` | ✅ (794 params) |
| Reference DSP build (`test_harness.exe`) | ✅ Working |
| Audio reference render (`test_ref.wav`) | ✅ Verified |

---

## ✅ Phase 5 — Engine Implementation (Complete)

### 5.1 Core DSP Modules (Milestone 5A)
| Module | Files | Status | Notes |
|--------|-------|--------|-------|
| `poly_values.h` | SIMD types, buffer contract | ✅ | Port from `framework/poly_values.h` + extensions |
| `processor.{h,cpp}` | Processor graph, I/O, `kMaxBufferSize=256` | ✅ | |
| `synth_module.{h,cpp}` | `SynthModule`, `Value`, `SmoothValue`, `ValueSwitch` | ✅ | |
| `voice_handler.{h,cpp}` | Polyphony, voice allocation, stealing | ✅ | |
| `wavetable.{h,cpp}` | 2048-frame lookup, FFT amplitude tables | ✅ | |
| `wave_frame.h` | Frame interpolation, mipmapping | ✅ | |
| `synth_oscillator.{h,cpp}` | Unison, phase distortion, spectral morph, stack | ✅ | Core milestone |
| `digital_svf.h` | SVF core (12/24dB, dual notch, shelving, etc.) | ✅ | **Phase 6** |
| `ladder_filter.h` | Moog 4-pole | ✅ | **Phase 6** |
| `diode_filter.h` | TB-303 diode ladder | ✅ | **Phase 6** |
| `dirty_filter.h` | Saturated analog | ✅ | **Phase 6** |
| `sallen_key_filter.h` | 2-pole Sallen-Key | ✅ | **Phase 7.4** Complete |
| `comb_filter.h` | Comb/flange | ✅ | **Phase 7.4** Complete |
| `formant_filter.h` | Formant / vocal tract | ✅ | **Phase 7.3** (FormantManager + 2 styles) |
| `phaser_filter.h` | All-pass cascade | ✅ | **Phase 6** |

### 5.2 Filters & Effects (Milestone 5B) — **Phase 6 + 7.3 + 7.4 Complete**
| Module | Files | Status |
|--------|-------|--------|
| `synth_filter.h` | Base class, cutoff/resonance mapping | ✅ |
| `digital_svf.h` | SVF core (Analog, Digital) | ✅ Faithful Vital port |
| `ladder_filter.h` | Moog 4-pole | ✅ |
| `diode_filter.h` | TB-303 diode ladder | ✅ |
| `dirty_filter.h` | Saturated analog | ✅ |
| `sallen_key_filter.h` | 2-pole Sallen-Key | ✅ **Phase 7.4 Complete** |
| `comb_filter.h` | Comb/flange | ✅ **Phase 7.4 Complete** |
| `formant_filter.h` + `vocal_tract.h` | Formant / vocal tract | ✅ **Phase 7.3 Complete** |
| `phaser_filter.h` | All-pass cascade | ✅ |
| `compressor.h` | Multiband Linkwitz-Riley | ✅ **Phase 7.7 Complete** |
| `delay.h` | Stereo/ping-pong template (`StereoDelay`, `MultiDelay`) | ✅ **Phase 7.6 Complete** |
| `distortion.h` | 6 distortion modes | ✅ **Phase 7.7 Complete** |
| `reverb.h` | Algorithmic all-pass network | ✅ **Phase 7.5 Complete** |
| `chorus.h` | Chorus effect | ✅ **Phase 7.5 Complete** |
| `flanger.h` / `phaser.h` / `eq.h` | Effect modules | ✅ **Phase 7.5 Complete** |

### 5.3 Modulation & MIDI (Milestone 5C)
| Module | Files | Status |
|--------|-------|--------|
| `envelope.h` | ADHDSR + power curves | ✅ |
| `synth_lfo.h` | Sync, fade, smooth, stereo | ✅ |
| `random_lfo.h` | Perlin, S&H, Sine, Lorenz | ✅ |
| `line_generator.h` | Point/curve generator | ⏳ |
| `modulation_connection_processor.h` | Matrix math, bipolar, stereo, line_mapping | ✅ |
| `midi_handler.h` | Note, CC, pitch bend, MPE | ✅ |

### 5.4 High-Level Engine & Presets (Milestone 5D)
| Module | Files | Status |
|--------|-------|--------|
| `sound_engine.h` | Top-level orchestration, oversampling, output chain | ✅ |
| `preset_loader.h` | `.vital` JSON parse, version migration, base64 | ⏳ |
| `parameter_registry.h` | `vital_parameters.json` driven control map | ⏳ |

---

## 🔄 Phase 7 — Modulation & Effects (In Progress)

| Task | Status |
|------|--------|
| Complete remaining filter types (Sallen-Key, Comb, Formant, Vocal Tract) | ✅ **All 4 complete** |
| **Port Chorus effect module** | ✅ **Complete** |
| **Port Flanger effect module** | ✅ **Complete** |
| **Port Phaser effect module** | ✅ **Complete** |
| **Port EQ effect module** | ✅ **Complete** |
| **Port Reverb effect module** | ✅ **Complete** |
| **Port Delay effect module** | ✅ **Complete** |
| **Port Distortion effect module** | ✅ **Complete** |
| **Port Compressor effect module** | ✅ **Complete (Phase 7.7)** |
| Modulation matrix UI / API | ⏳ |
| Preset loading (`.vital` JSON, base64 waveframe data) | ⏳ |
| Parameter automation / smoothing | ⏳ |

---

## ⏳ Phase 8 — Validation & Delivery

### 8.1 Audio Verification (Milestone 8A)
- [ ] A/B comparison suite passing (≥ 95% test cases within thresholds)
- [ ] User-provided preset compatibility (load, map, render without crash)
- [ ] Extreme modulation stress (no NaN, no allocation, stable CPU)
- [ ] **Phase 8 Presets**: `808_Cowbell.vital`, `Lucy Blake 001.vitalbank` (reserved)

### 8.2 Performance & Integration (Milestone 8B)
- [ ] Benchmarks at 44.1/48/96 kHz, 1×/2×/4×/8× oversampling
- [ ] C API + C++ RAII wrapper
- [ ] Standalone CLI renderer (`spectral_render`)
- [ ] VST3 wrapper (requires Steinberg VST3 SDK license)
- [ ] WebAssembly demo (Emscripten + WebAudio)

### 8.3 Documentation & Release (Milestone 8C)
- [ ] Finalize all `docs/*.md`
- [ ] `CHANGELOG.md` v0.1.0 release notes
- [ ] GitHub Release with binaries + source
- [ ] Example presets (original, not Vital factory)

---

## 🎯 Immediate Next Steps (This Week)

1. **Implement preset loading** with `.vital` JSON + base64 waveframe decode
2. **Build modulation matrix** API and parameter automation
3. **Begin Vocal Tract port** (Vital's implementation is a stub — needs physical modeling)
4. **Phase 8 validation** with `808_Cowbell.vital` and `Lucy Blake 001.vitalbank`

---

## 🔮 Future Enhancements (Post-v1.0)

| Feature | Effort | Value |
|---------|--------|-------|
| CLAP plugin format | Medium | Modern, open standard |
| AUv3 (iOS/macOS) | High | Mobile/DAW support |
| GPU compute (Metal/CUDA) | High | Massive polyphony (256+ voices) |
| Neural wavetable generation | Research | AI-assisted sound design |
| Collaborative preset sharing | Medium | Community ecosystem |
| Hardware MIDI controller integration | Low | Direct parameter mapping |

---

## 📊 Risk Register

| Risk | Likelihood | Impact | Mitigation |
|------|------------|--------|------------|
| Clean-room implementation drifts from Vital sonic behavior | Medium | High | Frequent A/B testing against reference build |
| GPLv3 compliance dispute | Low | Critical | Strict adherence to `LICENSE_COMPLIANCE.md`; obtain commercial license for proprietary use |
| Performance on legacy CPUs (no SSE2/AVX) | Medium | Medium | Fallback scalar path; document minimum ISA |
| Preset format edge cases (corrupted/partial JSON) | High | Medium | Robust JSON parsing with defaults + validation tool |
| Windows ARM64 support | Low | Low | Separate build config; lower priority |
