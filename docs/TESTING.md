# Testing Methodology — Spectral Synth Engine

---

## 🎯 Testing Goals

1. **Functional Correctness**: Every oscillator, filter, modulator, and effect produces mathematically valid output.
2. **Sonic Fidelity**: A/B audio comparison against original Vital DSP yields negligible difference (< -60 dB RMS diff for linear paths, perceptual match for nonlinearities).
3. **Preset Compatibility**: User-provided `.vital` presets load without errors, map all parameters accurately, and reproduce intended timbre.
4. **Real-Time Safety**: Zero heap allocations in `process()`, no NaN/Inf/denormals, stable under extreme parameter modulation.
5. **Performance**: Real-time factor > 10× at 44.1 kHz, 16 voices, 4× oversampling on reference CPU (Intel i5-3570).

---

## 🧪 Test Suite Architecture

```
spectral/tests/
├── unit/
│   ├── test_oscillator.cpp     # Wavetable lookup, phase distortion, unison, spectral morph
│   ├── test_filters.cpp        # 8 filter models, frequency response, resonance stability
│   ├── test_envelopes.cpp      # ADHDSR timing, power curves, retrigger
│   ├── test_lfo.cpp            # Sync, fade, smooth, random styles (Perlin/Lorenz)
│   ├── test_modulation.cpp     # Matrix routing, bipolar, stereo, line_mapping
│   ├── test_effects.cpp        # Chorus, Compressor, Delay, Distortion, Reverb, EQ
│   └── test_presets.cpp        # JSON parsing, version migration, base64 decode
├── integration/
│   ├── test_engine.cpp         # Full SoundEngine signal chain, oversampling, polyphony
│   ├── test_midi.cpp           # Note on/off, pitch bend, CC, MPE
│   └── test_ab_reference.cpp   # Automated comparison vs upstream_ref test_harness
└── fixtures/
    └── test_presets/           # Synthetic test .vital JSON files
```

---

## 🔬 A/B Audio Comparison (`tools/audio_compare.py`)

Compares Spectral Engine output against Vital reference (`test_ref.wav`):

| Metric | Target | Description |
|--------|--------|-------------|
| **RMS Difference (dB)** | `< -60 dB` (clean) / `< -40 dB` (nonlinear) | Time-domain sample-by-sample error |
| **Peak Amplitude Diff** | `< 0.01` | Maximum absolute sample deviation |
| **Spectral Centroid Diff** | `< 10 Hz` | Perceptual brightness match |
| **Harmonic Peak Match** | `> 99%` | Top-10 FFT bin frequencies & relative magnitudes |
| **Zero-Crossing Rate Diff** | `< 1%` | Pitch / phase stability |
| **NaN / Inf / Denormal Count** | `0` | Numerical stability |

### Running A/B Comparison
```bash
# Render identical MIDI + preset on both engines
./upstream_ref/test_harness.exe --preset test.vital --out ref.wav
./spectral_render.exe --preset test.vital --out spec.wav

# Compare
python tools/audio_compare.py spec.wav ref.wav --report diff_report.json
```

---

## 📋 Test Cases Matrix

### 1. Oscillators
- Single sine/saw/square wave at A4 (440 Hz), verify fundamental + harmonics via FFT
- Unison (1, 4, 8, 16 voices) with detune & stereo spread → verify L/R decorrelation and level compensation
- All 9 phase distortion types across 0..1 amount
- All 10 spectral morph types across wavetable frames
- 7 ms wavetable fade when modulating `wave_frame` rapidly (click-free check)

### 2. Filters
- Impulse & white-noise sweep across 8 models (`Analog`, `Dirty`, `Ladder`, `Digital`, `Diode`, `Formant`, `Comb`, `Phaser`)
- High resonance self-oscillation stability (no blow-up / NaN at 100% resonance)
- Key-tracking accuracy (cutoff tracks MIDI note 1:1 at 100%)
- Filter routing topologies (Osc1 → Filter1 → Filter2 serial vs parallel)

### 3. Modulators & Matrix
- Envelope ADHDSR stage durations against analytical `kQuartic` curve
- LFO tempo sync accuracy at 120 BPM (1/4 = 500 ms, 1/8 = 250 ms)
- Random LFO styles (Perlin continuity, S&H step hold, Lorenz boundedness)
- 64-slot modulation stress test with stereo inversion and power curves

### 4. Effects
- Bypass vs active for all 9 effects
- Effect chain permutation order (`effect_chain_order`)
- Distortion hard-clip / fold / bitcrush symmetry and anti-aliasing under 4× oversampling
- Reverb tail decay time matching `reverb_decay_time` T60

### 5. Polyphony & MIDI
- 32-voice chord stress test + voice stealing (`Newest`, `Oldest`, `RoundRobin`)
- Legato & portamento glide between notes
- Pitch bend range (`±2`, `±12`, `±48` semitones)
- MPE per-note pitch/slide/pressure isolation

---

## 🛡️ Continuous Checks

1. **Sanitizers** (Linux/GCC): `-fsanitize=address,undefined` on unit tests.
2. **Real-Time Allocator Guard**: Override `operator new` in test harness during `process()` to fail immediately on any audio-thread heap allocation.
3. **Preset Fuzzing**: Load randomized/partial `.vital` JSON payloads to verify graceful fallback on missing keys or out-of-range values.

---

## VST3 Plugin Validation (SDK Validator)

The built plugin bundle is validated with the official VST3 SDK validator, which exercises the
component through a real host-like sequence (module loading, bus/parameter discovery, state
transitions, processing at many sample rates, parameter flush, and thread safety).

### Building the validator on MinGW

The SDK's validator uses `wmain` on Windows, so MinGW must link it with `-municode`; otherwise the
link fails with `undefined reference to 'WinMain'`. If `cmake --build build --target validator`
fails, link manually from the build directory:

```powershell
& g++.exe -Wno-multichar -O3 -DNDEBUG -static -static-libgcc -static-libstdc++ `
    -Wl,--no-undefined "@CMakeFiles\validator.Release.rsp" -municode `
    -o bin\Release\validator.exe
```

### Running it

```powershell
.\bin\Release\validator.exe "C:\Program Files\Common Files\VST3\Spectral Synth.vst3\Contents\x86_64-win\Spectral Synth.vst3"
```

### Expected result (v1.0.0)

```
Result: 47 tests passed, 0 tests failed
```

Coverage includes: bundle structure, class scanning, bus and speaker arrangements, parameter
discovery and text round-trip, unit/program scanning, state transitions, bus activation, suspend/
resume, process at 22.05 kHz-1.2 MHz, variable block size, silence flags/processing, parameter
flush (no audio buffers), automation accuracy, and process-in-another-thread.

Notes:
- A bypass parameter is intentionally absent (the plugin is a generator, not an effect).
- 64-bit audio processing is not supported by design; the validator reports those cases as skipped.
- The plugin has no custom editor; hosts show their generic parameter UI.
