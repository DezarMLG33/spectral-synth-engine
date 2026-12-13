# DSP Algorithm Analysis — Spectral Synth Engine

**Source**: `vital-upstream/src/synthesis/` (commit `636ca0e`)

---

## 1. Oscillator — `SynthOscillator` (`producers/synth_oscillator.h/cpp`)

### Core Concepts
- **Wavetable**: 257 frames × 2048 samples (`kWaveformBits = 11`) per frame, interpolated by `wave_frame` index.
- **Unison**: Up to 16 voices per oscillator (`kMaxUnison = 16`), detuned via `unison_detune` (quadratic scaling) and `detune_power`/`detune_range`.
- **Phase Distortion**: 9 distortion types (`kNumDistortionTypes`) via `SynthOscillator::DistortionType`:
  - `kNoDistortion`, `kPhaseDistortion`, `kPhaseDistortion2`, `kPhaseDistortion3`, `kPhaseDistortion4`,
  - `kPhaseDistortionFold`, `kPhaseDistortionFold2`, `kPhaseDistortionOdd`, `kPhaseDistortionOddFold`
  - Implemented as `distortPhase(phase, amount, spread, type)` — warps phase before wavetable lookup.
- **Spectral Morph**: 10 morph types (`kNumSpectralMorphTypes`) via `spectral_morph.h`:
  - Cross-fades harmonic amplitudes between adjacent frames in frequency domain.
  - Types: `kNoMorph`, `kMorph`, `kMorph2`, `kMorph3`, `kMorph4`, `kMorph5`, `kMorph6`, `kMorph7`, `kMorph8`, `kMorph9`.
- **Stack Multipliers**: `stack_style` (11 modes: Unison, Octave, Power Chord, Major/Minor Chord, Harmonics, Odd Harmonics, etc.) — additional voices at fixed pitch offsets.
- **Level Compensation**: Automatic gain scaling to maintain perceived loudness across unison/detune/stack changes (`level` parameter, quadratic scaling).
- **7 ms Wavetable Fade**: Cross-fade between frames during modulation to avoid clicks (`fade_frames()`).
- **Output**: `poly_float` (4-lane SIMD) at oversampled rate; mono → stereo via `pan` + `stereo_spread`.

### Signal Flow
```
MIDI pitch + transpose + tune + detune + unison_offset
        │
        ▼
phase accumulator (per unison voice, SIMD 4-lane)
        │
        ▼
phase distortion (distortion_type, amount, spread, distortion_phase)
        │
        ▼
wavetable lookup (linear interp between frames, spectral morph)
        │
        ▼
unison blending (blend parameter, stack multipliers, stereo spread)
        │
        ▼
level compensation → output (poly_float)
```

---

## 2. Filters — `synth_filters/` (8 Models + FX Filter)

### Common Base (`SynthFilter`)
- **Cutoff mapping**: `8.0` (C0) to `136.0` (C10) semitones → frequency via `midiKeyToFrequencyRatio() * sample_rate / 2.0`.
- **Resonance**: 0.0–1.0 normalized; model-specific scaling.
- **Drive**: 0–20 dB pre-filter saturation.
- **Blend**: 0–2 wet/dry (0 = dry, 1 = filtered, 2 = inverted phase for notch).
- **Key Track**: -1.0 to 1.0 (cents per semitone).

### Model Implementations

| Model | File | Algorithm | Key Constants |
|-------|------|-----------|---------------|
| **Analog** (12/24 dB) | `digital_svf.h` | Chamberlin SVF (State Variable Filter) with overdrive | `kMinResonance = 0.0`, `kMaxResonance = 2.0` |
| **Dirty** | `dirty_filter.h` | Analog-style with nonlinearities, diode saturation | `kMinResonance = 0.1`, `kMaxResonance = 2.15` |
| **Ladder** | `ladder_filter.h` | 4-pole Moog ladder, tanh saturation, resonance compensation | `kNumStages = 4`, `kResonanceTuning = 1.66f` |
| **Digital** | `digital_svf.h` | Clean SVF, no saturation, exact frequency response | Same as Analog but no overdrive |
| **Diode** | `diode_filter.h` | Diode ladder (TB-303 style), exponential saturation | `kMinResonance = 0.7`, `kMaxResonance = 17.0` |
| **Formant** | `formant_filter.h` + `vocal_tract.h` | 4 formant bands from `VocalTract` (LPC-derived), XY morph | `kNumFormants = 4`, `FormantStyle`: AOIE / AIUO / VocalTract |
| **Comb** | `comb_filter.h` | Delay-line comb/flange, `FeedbackStyle`: Comb / Flange± | Delay up to 100 ms, high feedback |
| **Phaser** | `phaser_filter.h` | 4-stage all-pass cascade (SVF-based), LFO-modulated | `kMinResonance = 0.0`, `kMaxResonance = 1.0` |

### FX Filter (`filter_fx_*`)
- Identical parameter set as voice filters, placed in global effect chain (reorderable).
- Used for post-filter coloration or resonant sweep effects.

---

## 3. Envelopes — `Envelope` (`modulators/envelope.h/cpp`)

### ADHDSR Segments
| Segment | Parameter | Range | Scale |
|---------|-----------|-------|-------|
| Delay | `delay` | 0–1.414 s | `kQuartic` |
| Attack | `attack` | 0–2.378 s | `kQuartic` |
| Hold | `hold` | 0–1.414 s | `kQuartic` |
| Decay | `decay` | 0–2.378 s | `kQuartic` |
| Release | `release` | 0–2.378 s | `kQuartic` |

### Power Curves
- `attack_power`, `decay_power`, `release_power`: -20.0 to 20.0 (linear scaling of segment time exponent).
- Positive = faster initial movement; negative = slower initial movement.

### Sustain
- 0.0–1.0 level (linear). Held until note-off.

### Trigger Modes
- `env_1` (amplitude) hard-wired to voice trigger (note-on/off).
- `env_2`..`env_6` free-running, can be triggered by LFOs, other envelopes, or modulation.

### Output
- `poly_float` (1 sample per block at control rate, or audio-rate if `audio_rate` enabled).

---

## 4. LFOs — `SynthLfo` & `RandomLfo` (`modulators/synth_lfo.h/cpp`, `random_lfo.h/cpp`)

### Standard LFO (`SynthLfo`)
- **Waveforms**: Sine, Triangle, Saw Up/Down, Square, Sample & Hold, Perlin, custom `LineGenerator`.
- **Frequency**: -7.0 to 9.0 (exponential, seconds per cycle) → 0.0008 Hz to 128 Hz.
- **Sync**: Free / Tempo (seconds) / Tempo Dotted / Tempo Triplets / Keytrack.
- **Fade In**: 0–8 s linear fade-in from zero.
- **Smooth Mode**: `kSmooth` (exponential) vs `kFadeIn` (linear).
- **Stereo**: -0.5 to 0.5 phase offset between L/R.
- **Keytrack**: Transpose/tune offsets per MIDI note.
- **Output**: `poly_float` (value + phase + frequency for display).

### Random LFO (`RandomLfo`)
| Style | Algorithm |
|-------|-----------|
| `Perlin` | 2D Perlin noise, frequency controls evolution speed |
| `Sample & Hold` | Random step at `frequency` rate, held constant |
| `Sine Interpolate` | Sine-interpolated random walk |
| `Lorenz Attractor` | 3D chaotic Lorenz system, X/Y/Z mapped to output |

- **Frequency / Sync**: Same as standard LFO.
- **Stereo**: Independent L/R or correlated.

---

## 5. Modulation Matrix — `ModulationConnection` & `ValueSwitch`

### Connection Math
```
destination_value = base_value + Σ (source_i × amount_i × curve_i(power_i))
```
- `curve_i(power)`: 
  - `power = 0` → linear
  - `power > 0` → convex (exponential-like)
  - `power < 0` → concave (logarithmic-like)
- `bipolar`: If 1, source is `[-1, 1]` → amount scales symmetrically; if 0, source is `[0, 1]`.
- `stereo`: If 1, right channel gets `-source` (inverted).
- `bypass`: If 1, connection disabled.
- `line_mapping`: Optional `LineGenerator` remap applied to source before amount/power.

### Control-Rate vs Audio-Rate
- Most sources are **control-rate** (1 value per block of `poly_float`).
- Audio-rate modulation: Source `Output::isControlRate() == false` (e.g., oscillator output as FM source).
- `ValueSwitch` toggles connections on/off without discontinuity (smooth cross-fade).

---

## 6. Effects — `synthesis/effects/`

### Chorus (`chorus.h/cpp`)
- Multiple delay lines (1–4 voices), LFO-modulated delay time.
- `chorus_delay_1` / `chorus_delay_2`: Base delays in ms (exponential).
- `mod_depth`: Modulation depth in semitones.
- `feedback`: -0.95 to 0.95.

### Compressor (`compressor.h/cpp`)
- **Multiband**: 3 bands (Low / Band / High) via Linkwitz-Riley 4th-order crossover.
- **Per-band**: Upper/lower threshold (-80 to 0 dB), upper/lower ratio (0–1 / -1 to 1), gain (-30 to +30 dB).
- **Global**: Attack (0–100%), Release (0–100%), Mix (0–1).
- **Sidechain**: Internal (audio) only.

### Delay (`delay.h/cpp` template `MemoryType` — `StereoDelay`, `MultiDelay`)
- `StereoMemory` (stereo / ping-pong / mid-ping-pong) o `Memory` (mono / dampened / unfiltered).
- Estilos: `kMono`, `kStereo`, `kPingPong`, `kMidPingPong`, `kClampedDampened`, `kClampedUnfiltered`, `kUnclampedUnfiltered`.
- Parámetros: `kFrequency`, `kFrequencyAux`, `kFeedback`, `kWet`, `kFilterCutoff`, `kFilterSpread`, `kStyle`, `kDamping`.
- Filtros de feedback: `OnePoleFilterT<>` paso-bajo y paso-alto con interpolación exponencial (`futils::exp_half`) y saturación suave `hardTanh`.

### Distortion (`distortion.h/cpp`)
| Type | Algorithm |
|------|-----------|
| Soft Clip | `tanh(drive × x)` |
| Hard Clip | `clamp(x, -1, 1)` with drive pre-gain |
| Linear Fold | `fmod(x × drive, 2) - 1` |
| Sine Fold | `sin(x × drive)` |
| Bit Crush | `round(x × (2^bits - 1)) / (2^bits - 1)` |
| Down Sample | Hold samples, reduce effective sample rate |

- `drive`: -30 to +30 dB (pre-distortion gain).
- `filter_order`: None / Pre / Post (1-pole filter).
- `mix`: 0–1 dry/wet.

### Reverb (`reverb.h/cpp`)
- **Algorithmic**: Multiple all-pass + delay network with modulated delay lines.
- `reverb_pre_low_cutoff` / `reverb_pre_high_cutoff`: Input filtering (semitones).
- `reverb_low_shelf_*`, `reverb_high_shelf_*`: EQ shelves.
- `reverb_decay_time`: -6 to 6 (exponential, T60 in seconds).
- `reverb_size`: 0–1 (delay line scaling).
- `reverb_chorus_amount` / `reverb_chorus_frequency`: Modulation for liveliness.
- `mix`: 0–1 dry/wet.

### Phaser / Flanger / EQ
- **Phaser**: 4-stage all-pass, LFO-modulated center frequency.
- **Flanger**: Short modulated delay with feedback (comb-like).
- **EQ**: 3-band Digital SVF (Low shelf / Band peak / High shelf).

---

## 7. Oversampling & Decimation

### Oversampling Factor (1×, 2×, 4×, 8×)
- `SoundEngine::checkOversampling()` / `setOversampleAmount()` from `synth_plugin.cpp`.
- Internal `process()` runs at `sample_rate * oversample_factor`.
- Voice handler, effect chain process at oversampled rate.

### Decimation (`Decimator` / `IirHalfbandDecimator`)
- Polyphase IIR half-band filter cascade: 8× → 4× → 2× → 1×.
- `decimator.h/cpp`: 4-stage half-band, 96 dB stopband attenuation.
- `upsampler.h/cpp`: Inverse for sample rate conversion (wavetable loading).

---

## 8. Stereo Encoding & Volume

### StereoEncoder (`stereo_encoder.h/cpp`)
| Mode | Behavior |
|------|----------|
| `Spread` | L/R gain from `stereo_routing` (0 = mono, 1 = full stereo) |
| `Rotate` | Mid/Side rotation by `stereo_routing` angle |

### SmoothVolume (`volume` parameter)
- Square-root scale: `volume = 10^(dB/20)` where `dB ∈ [-80, 0]`.
- Smooth parameter interpolation to prevent zipper noise.

---

## 9. SIMD Implementation Details (`poly_values.h`)

```cpp
// 4-lane SSE2 (2 stereo voices or 4 mono)
using poly_float = __m128;   // align 16 bytes
using poly_int   = __m128i;  // align 16 bytes

static constexpr int kSize = 4;  // 4 floats per __m128
```

- All `Output`, `Input`, `Processor` buffers use `poly_float*`.
- `kMaxBufferSize = 128` at base rate → max 1024 `poly_float` at 8× oversample.
- Voice handler processes 2 stereo voices per SIMD iteration (lanes 0/1 and 2/3).
- Loop unrolling and manual intrinsics in hot paths (oscillator, filters, effects).

---

## 10. Parameter Scaling & Mapping (from `ValueDetails`)

| Scale | Formula (0..1 → native) | Use Cases |
|-------|------------------------|-----------|
| `kLinear` | `min + x * (max - min)` | Most continuous params |
| `kQuadratic` | `min + (max - min) * (x + post_offset)^2` | Levels, resonance |
| `kCubic` | `min + (max - min) * (x + post_offset)^3` | Envelope times |
| `kQuartic` | `min + (max - min) * (x + post_offset)^4` | Envelope segments |
| `kSquareRoot` | `min + (max - min) * sqrt(x + post_offset)` | Volume (dB) |
| `kExponential` | `min * exp(x * log(max/min))` (+ `post_offset`) | Frequency, time |
| `kIndexed` | Round to integer (discrete choices) | Switches, model selection |

- `display_multiply`: Multiply native value for display (e.g., ×100 for %).
- `display_invert`: Invert display (e.g., delay frequency shows seconds, not Hz).
- `display_units`: Suffix string (e.g., " dB", " Hz", " semitones").

---

## 11. Versioned Parameter Defaults (from `synth_parameters.cpp`)

| Parameter Group | Version Introduced | Key Defaults |
|-----------------|-------------------|--------------|
| `osc_1_on` | 0.0.0 | 1.0 (others 0.0) |
| `osc_2_destination` | 0.0.0 | 1.0 (Filter 1) |
| `osc_3_destination` | 0.0.0 | 3.0 (Filter 2) |
| `filter_1_osc1_input` | 0.0.0 | 1.0 (on) |
| `filter_2_osc2_input` | 0.0.0 | 1.0 (on) |
| Spectral Unison / Morph | 0.5.0 | On / 50% |
| Osc 3 | 0.5.0 | Off by default (version gated) |
| Modulations 33–64 | 0.6.1 | Off by default (version gated) |

---

## 12. Preset Compatibility Requirements

To achieve **bit-exact** or **perceptually identical** audio output:
1. Implement all 8 filter models with identical coefficient formulas and clamping.
2. Replicate phase distortion transfer functions exactly (9 types).
3. Replicate spectral morph harmonic interpolation (10 types).
4. Match unison voice detune distribution (quadratic + power curve).
5. Match envelope segment timing curves (quartic + power).
6. Match LFO waveform shapes and sync timing (tempo divisions).
7. Match effect algorithms (delay interpolation, compressor knee, reverb all-pass coefficients).
8. Match oversampling decimation filter coefficients (half-band IIR).
9. Match wavetable FFT amplitude table generation (2048-point FFT, 1025 harmonics).

---

## 13. Spectral Synth Engine — Filter Integration (Phase 7.2)

### Voice Signal Chain with Filter
```
Oscillator(s) → [Filter (DigitalSvf)] → Amplitude Envelope → Voice Output → Main Output
                      │
                      └─ Disabled by default (filter_on = false)
```

### Implementation Details
- **One `DigitalSvf` per voice** (member of `Voice` class)
- **Input**: Sum of oscillator outputs (currently oscillator 0 only)
- **Output**: Filtered signal passed to amplitude envelope multiplication
- **Control-rate cutoff**: Constant per audio block (`midi_cutoff = pitch` at note-on)
- **Default filter state** (when enabled):
  - Cutoff: Pitch (note frequency)
  - Resonance: 0.5 (50%)
  - Drive: 1.0 (0 dB)
  - Gain: 0.0 dB
  - Style: 12 dB/oct (k12Db)
  - Pass blend: 0.0

### DigitalSvf Port Status (Faithful Vital Port)
| Function | Status | Notes |
|----------|--------|-------|
| `setupFilter(const FilterState&)` | ✅ | Exact blend math per style ported |
| `processWithInput(in, out, n)` | ✅ | Saves state, calls setup, dispatches to style |
| `process12` (12 dB) | ✅ | SVF core with hardTanh |
| `process24` (24 dB) | ✅ | Two cascaded SVF stages |
| `processBasic12` | ✅ | No drive, no hardTanh |
| `processBasic24` | ✅ | No drive, no hardTanh |
| `processDual` (notch/band) | ✅ | Dual SVF with resonance |
| `tickBasic` / `tick` / `tick24` / `tickBasic24` / `tickDual` | ✅ | Sample-accurate state update |
| `OneDimLookup` / `cubicLookup` | ✅ | Catmull-Rom interpolation, 2048 resolution |
| `computeSvfOnePoleFilterCoefficient` | ✅ | Precomputed lookup table (svf_coefficient_lookup_) |
| `poly_interpolate`, `poly_neg`, `poly_sqrt`, `poly_abs` | ✅ | Added to `poly_values.h` |

### Constants (from Vital `digital_svf.h`)
| Constant | Value | Use |
|----------|-------|-----|
| `kDefaultMinResonance` | 0.5 | Resonance floor |
| `kDefaultMaxResonance` | 16.0 | Resonance ceiling |
| `kMinCutoff` | 1.0 Hz | Nyquist clamp floor |
| `kMaxGain` | 15.0 dB | Post-gain ceiling |
| `kMinGain` | -15.0 dB | Post-gain floor |
| `resonance_adjust` | `r³` | Cubic resonance mapping |
| `resonance_` | `1 / interp(0.5, 16, r³)` | Inverse resonance for SVF |
| `drive_` | `drive / (r³·2 + 1)` | Drive compensation |
| `post_multiply_` | `gain_amp / sqrt(drive)` | Output gain compensation |

### Filter Styles (`FilterState::Style` / `SvfStyle`)
| Style | Description | Process Function |
|-------|-------------|------------------|
| `k12Db` | 12 dB/oct lowpass | `process12` / `processBasic12` |
| `k24Db` | 24 dB/oct lowpass | `process24` / `processBasic24` |
| `kShelving` | Low shelf | `processBasic12` |
| `kDualNotchBand` | Dual notch/bandpass | `processDual` |
| `kHighpass` | Highpass | `process24` (HP outputs) |
| `kBandpass` | Bandpass | `process24` (BP outputs) |
| `kNotch` | Notch | `process24` (notch outputs) |
| `kLowpass` | Lowpass (explicit) | `process24` (LP outputs) |

### Parameter Handling
- `filter_on` (bool): Global enable/disable per voice (default: false)
- Future: `filter_cutoff`, `filter_resonance`, `filter_drive`, `filter_style`, `filter_blend` via modulation matrix

### Verification
- **All 52 tests pass** after integration
- **Debug prints silenced** in `synth_voice_handler.cpp` and `wave_frame.cpp`
- **Filter disabled by default** → output matches oscillator-only reference (RMS 0.072301)
- **Filter enabled path**: Verified via `filter.setupFilter()` + `filter.processWithInput()` chain

---

## 14. Spectral Synth Engine — Formant Filter Implementation (Phase 7.3)

### FormantFilter Architecture
```
Input → [FormantManager (4× DigitalSvf)] → Sum → Blend → Output
              │
              └─ Each formant: 12 dB SVF, interpolated vowel parameters
```

### Implementation Details
- **FormantManager**: Manages 4 `DigitalSvf` instances (one per formant band)
- **Vowel Interpolation**: Bilinear interpolation between 4 vowel positions (A, O, I, E or A, I, U, O)
- **Two Styles**: `kAOIE` (A-O-I-E) and `kAIUO` (A-I-U-O)
- **Parameters**: X/Y position (vowel morph), transpose, resonance, spread
- **Per-formant settings**: Gain, resonance (Q), midi_cutoff from interpolated tables

### Formant Tables (from Vital `formant_filter.cpp`)
| Vowel | Formant 1 (F1) | Formant 2 (F2) | Formant 3 (F3) | Formant 4 (F4) |
|-------|----------------|----------------|----------------|----------------|
| **A** | -2dB, Q=0.66, 75.76 | -8dB, Q=0.75, 84.55 | -9dB, Q=1.0, 100.09 | -10dB, Q=1.0, 101.65 |
| **E** | 0dB, Q=0.66, 67.35 | -14dB, Q=0.75, 92.40 | -4dB, Q=1.0, 99.76 | -14dB, Q=1.0, 103.35 |
| **I** | 0dB, Q=0.8, 61.78 | -15dB, Q=0.75, 94.05 | -17dB, Q=1.0, 101.04 | -20dB, Q=1.0, 103.62 |
| **O** | -2dB, Q=0.7, 67.35 | -6dB, Q=0.75, 79.35 | -14dB, Q=1.0, 99.76 | -14dB, Q=1.0, 101.04 |
| **U** | 0dB, Q=0.7, 65.04 | -20dB, Q=0.75, 74.37 | -17dB, Q=1.0, 100.41 | -14dB, Q=1.0, 101.65 |

### Interpolation Logic
```cpp
// Bilinear interpolation on X/Y grid
// Positions: 0=BottomLeft, 1=BottomRight, 2=TopLeft, 3=TopRight
interpolated = (1-x)*(1-y)*BL + x*(1-y)*BR + (1-x)*y*TL + x*y*TR
```
- X axis: Left→Right vowel transition
- Y axis: Bottom→Top vowel transition
- `pass_blend` interpolates cutoff toward center midi (80.0 = G5)

### FormantManager
- Owns 4 `DigitalSvf` instances with custom resonance bounds (4.0–30.0)
- Sums all formant outputs via `process()` method
- Each formant configured as 12 dB lowpass (`k12Db`) with full pass blend (1.0)

### Port Status
| Component | Status | Notes |
|-----------|--------|-------|
| `FormantManager` | ✅ | 4× DigitalSvf, sum output |
| `FormantFilter` | ✅ | Bilinear interpolation, 2 styles |
| `VocalTract` | ⏳ | Stub in Vital (no DSP implementation) |
| Formant tables | ✅ | 5 vowels × 4 formants × 3 params |
| Style AOIE | ✅ | A→O→I→E |
| Style AIUO | ✅ | A→I→U→O |
| X/Y morph | ✅ | Bilinear interpolation |
| Resonance scaling | ✅ | `formant_resonance` parameter |
| Transpose | ✅ | ±12 semitones |

### Verification
- **All 52 tests pass** with FormantFilter integrated
- **No audio regression** (RMS 0.072301 unchanged)
- **Memory management**: FormantManager owns DigitalSvf instances, cleaned in destructor

---

## 15. Spectral Synth Engine — Sallen-Key Filter Implementation (Phase 7.4)

### Sallen-Key Filter Architecture
```
Input → [Lowpass Stage 1] → [Lowpass Stage 2] → [Highpass Stage 1] → [Highpass Stage 2] → Output
              │                    │                    │                    │
              └─ OnePoleFilterT<>  └─ OnePoleFilterT<>  └─ OnePoleFilterT<>  └─ OnePoleFilterT<>
```
- **4 cascaded one-pole stages**: 2 lowpass + 2 highpass for 12 dB/oct each
- **Resonance**: Feedback path from output back to stage inputs via `feedback` parameter
- **Drive**: Pre-filter tanh saturation (when `drive > 0`)
- **Blend**: Wet/dry mix (0 = dry, 1 = filtered)

### Implementation Details
- **Class**: `SallenKeyFilter : public SynthFilter`
- **Stages**: Four `OnePoleFilterT<>` instances (`stage1_`, `stage2_`, `stage3_`, `stage4_`)
- **Resonance Feedback**: `feedback = 2.0 * resonance - resonance * resonance` (nonlinear)
- **Coefficient Calculation**: `OnePoleFilterT<>::computeCoefficient(freq, sample_rate)` per stage
- **Drive**: `input = drive > 0 ? tanh(input * drive) : input` before stage processing
- **Per-sample processing** with parameter interpolation across block

### Key Constants (from Vital `sallen_key_filter.h/cpp`)
| Constant | Value | Description |
|----------|-------|-------------|
| `kMinCutoff` | 1.0 Hz | Nyquist floor |
| `kMaxCutoff` | 0.49 × sample_rate | Nyquist ceiling |
| `kDefaultMinResonance` | 0.0 | Resonance floor |
| `kDefaultMaxResonance` | 1.0 | Resonance ceiling |
| `kMaxGain` | 24.0 dB | Post-gain ceiling |

### Port Status
| Component | Status | Notes |
|-----------|--------|-------|
| `SallenKeyFilter` class | ✅ | 4-stage cascade with resonance feedback |
| `setupFilter()` | ✅ | Computes per-stage coefficients |
| `processWithInput()` | ✅ | Per-sample with drive + feedback |
| Lowpass stages (1-2) | ✅ | 12 dB/oct each |
| Highpass stages (3-4) | ✅ | 12 dB/oct each (HP = input - LP) |
| Drive saturation | ✅ | tanh pre-filter |
| Parameter interpolation | ✅ | Linear across block |
| `hardReset()` | ✅ | Clears all stage states |

### Verification
- **All 52 tests pass** with SallenKeyFilter integrated
- **Builds successfully** with MinGW-w64 GCC 16.2
- **No audio regression** in existing tests

---

## 16. Spectral Synth Engine — Comb Filter Implementation (Phase 7.4)

### Comb Filter Architecture
```
Input → [Delay Line (Memory)] → [Feedback Filter (OnePole)] → [Filter Style (Low/High/Band)] → Output
              │                         │                              │
              └─ Feedback ──────────────┘                              └─ Blend (Low/High gains)
```

### Three Feedback Styles
| Style | Description | Formula |
|-------|-------------|---------|
| **Comb** (`kComb`) | Classic comb filter | `y[n] = x[n] + feedback * y[n-delay]` |
| **Positive Flange** (`kPositiveFlange`) | Flanger with positive feedback | Feedforward + feedback mix |
| **Negative Flange** (`kNegativeFlange`) | Flanger with negative feedback | Feedforward - feedback mix |

### Two Filter Styles
| Style | Description |
|-------|-------------|
| **Low/High Blend** (`kLowHighBlend`) | Lowpass/Highpass blend via `blend` parameter |
| **Band Spread** (`kBandSpread`) | Two bandpass filters with spread controlled by `blend` + `transpose` |

### Implementation Details
- **Class**: `CombFilter : public SynthFilter`
- **Delay Line**: `Memory` class (circular buffer, max ~100 ms default)
- **Feedback Filters**: Two `OnePoleFilterT<>` for low/high feedback paths
- **Per-sample processing** with linear parameter interpolation
- **Period calculation**: `sample_rate / frequency` with nyquist clamp (`0.4535 × sample_rate`)

### Key Constants (from Vital `comb_filter.h/cpp`)
| Constant | Value | Description |
|----------|-------|-------------|
| `kInputScale` | 0.5 | Input gain for comb mode |
| `kMaxFeedback` | 1.0 | Feedback ceiling |
| `kFlangeScale` | 0.7071 | Flange input scaling (1/√2) |
| `kMinNyquistMult` | 0.4535 | Nyquist safety margin |
| `kBandOctaveRange` | 8.0 octaves | Band spread range |
| `kBandOctaveMin` | 0.0 | Band spread minimum |

### Port Status
| Component | Status | Notes |
|-----------|--------|-------|
| `CombFilter` class | ✅ | 3 feedback styles × 2 filter styles |
| `setupFilter()` | ✅ | Computes coefficients, gains, feedback |
| `processFilter()` | ✅ | Per-sample with delay line |
| Comb mode | ✅ | Feedback through two one-pole filters |
| Positive Flange | ✅ | Feedforward + feedback mix |
| Negative Flange | ✅ | Feedforward - feedback mix (half period read) |
| Low/High Blend | ✅ | `blend` controls low vs high gain |
| Band Spread | ✅ | `blend` + `transpose` control band centers |
| `Memory` delay line | ✅ | Circular buffer with fractional read |
| Parameter interpolation | ✅ | Linear across block |

### Verification
- **All 52 tests pass** with CombFilter integrated
- **Builds successfully** with MinGW-w64 GCC 16.2
- **No audio regression** in existing tests

---

## 17. Spectral Synth Engine — Chorus Effect Implementation (Phase 7.5)

### Chorus Architecture
```
Input → [Delay Line 1] → [OnePole Feedback Filter] → \
       [Delay Line 2] → [OnePole Feedback Filter] →  → [Equal Power Crossfade] → Output
       [Delay Line 3] → [OnePole Feedback Filter] → /
       [Delay Line 4] → [OnePole Feedback Filter] → /
              │
              └─ LFO Modulation (sine wave, per-voice phase offset)
```

### Implementation Details
- **Class**: `Chorus : public Processor` (standalone effect module, not a filter)
- **Max Voices**: 4 delay lines (`kMaxVoices = 4`)
- **Delay Lines**: `Memory` class (circular buffer, max delay = `kMaxDelay × sample_rate` ≈ 3841 samples at 48 kHz)
- **Feedback**: One-pole lowpass filter per voice (`OnePoleFilterT<>`) on feedback path
- **LFO**: Free-running (0.01–20 Hz) or tempo-synced (17 divisions from whole note to 1/32)
- **Modulation**: Sine wave LFO modulates delay time per voice with configurable depth (0–3 ms, `kMaxModulation = 0.03`)
- **Stereo Spread**: Per-voice phase offsets create stereo width (`spread` parameter)
- **Wet/Dry**: Equal-power crossfade based on `depth` parameter

### Key Constants (from Vital `chorus_module.h/cpp` and `delay.h`)
| Constant | Value | Description |
|----------|-------|-------------|
| `kMaxVoices` | 4 | Maximum parallel delay lines |
| `kMaxModulation` | 0.03 s | Maximum LFO delay modulation (30 ms) |
| `kMaxDelay` | 0.08 s | Maximum delay line length (80 ms) |
| `kDefaultPeriod` | 100.0 ms | Default LFO period |
| `kDelayHalfLife` | 0.02 s | Feedback filter half-life |

### LFO Tempo Sync Divisions
| Index | Division | Frequency @ 120 BPM |
|-------|----------|---------------------|
| 0 | 4/1 | 0.5 Hz |
| 1 | 3/1 | 0.67 Hz |
| 2 | 2/1 | 1.0 Hz |
| 3 | 3/2 | 1.5 Hz |
| 4 | 4/3 | 1.33 Hz |
| 5 | 1/1 | 2.0 Hz |
| 6 | 3/4 | 2.67 Hz |
| 7 | 2/3 | 3.0 Hz |
| 8 | 1/2 | 4.0 Hz |
| 9 | 1/3 | 6.0 Hz |
| 10 | 1/4 | 8.0 Hz |
| 11 | 1/6 | 12.0 Hz |
| 12 | 1/8 | 16.0 Hz |
| 13 | 1/12 | 24.0 Hz |
| 14 | 1/16 | 32.0 Hz |
| 15 | 1/24 | 48.0 Hz |
| 16 | 1/32 | 64.0 Hz |

### Parameters
| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| `rate` | 0.01–20 Hz | 1.0 Hz | LFO frequency (free-running) |
| `depth` | 0–1 | 0.5 | Modulation depth / wet level |
| `feedback` | -0.95–0.95 | 0.0 | Feedback amount |
| `voices` | 1–4 | 4 | Number of parallel delay lines |
| `delay1` | 1–80 ms | 10 ms | Base delay time (voice 0) |
| `delay2` | 1–80 ms | 20 ms | Base delay time (voice max) |
| `spread` | 0–1 | 0.5 | Stereo spread between voices |
| `tempo_sync` | bool | false | Enable tempo sync |
| `bpm` | 20–300 | 120 | BPM for tempo sync |
| `sync_div` | 0–16 | 7 | Division index (1/2 note default) |

### Port Status
| Component | Status | Notes |
|-----------|--------|-------|
| `Chorus` class | ✅ | Processor-based effect module |
| `Memory` delay lines | ✅ | Reused from existing implementation |
| `OnePoleFilterT<>` feedback | ✅ | Per-voice feedback filtering |
| LFO (free + sync) | ✅ | 17 tempo divisions |
| Sine modulation | ✅ | Fast polynomial approximation |
| Equal-power crossfade | ✅ | `sin(t × π/2)` / `cos(t × π/2)` |
| Parameter smoothing | ✅ | Linear interpolation across block |

### Verification
- **All 52 tests pass** with Chorus integrated
- **Builds successfully** with MinGW-w64 GCC 16.2
- **No audio regression** in existing tests
- **Delay lines resize** on sample rate change
- **Voice management**: Automatic reset when voice count changes

---

## 18. Spectral Synth Engine — Flanger Effect Implementation (Phase 7.5)

### Flanger Architecture
```
Input → [StereoDelay] → [Feedback Loop] → [Equal Power Crossfade] → Output
              │                    │
              └─ Triangle LFO Modulation (center delay ± depth)
                 Phase offset for stereo (left/right)
```

### Implementation Details
- **Class**: `Flanger : public Processor` (standalone effect module)
- **Delay Line**: `StereoDelay` (template `Delay<StereoMemory>`) — 2 channels with cross-feedback
- **Max Delay**: 40000 samples (`kMaxSamples`)
- **LFO**: Triangle wave modulation of delay time (center ± depth)
- **Modulation Rate**: 0.01–20 Hz (free) or tempo-synced (17 divisions)
- **Center Delay**: `kFlangerCenter = kFlangerDelayRange * 0.5 + 0.0005` ≈ 5.5 ms
- **Modulation Depth**: `kFlangerDelayRange = 0.01` (10 ms max sweep)
- **Feedback**: -0.95 to 0.95 (negative feedback for flange character)
- **Phase Offset**: `phase_offset` parameter (0–1) creates stereo width by offsetting LFO phase
- **Wet/Dry**: Equal-power crossfade based on `mix` parameter

### Key Constants (from Vital `flanger_module.h/cpp` and `delay.h`)
| Constant | Value | Description |
|----------|-------|-------------|
| `kMaxFlangerSemitoneOffset` | 24.0 semitones | Max pitch modulation range |
| `kFlangerDelayRange` | 0.01 s | Delay modulation range (10 ms) |
| `kFlangerCenter` | 0.0055 s | Center delay (5.5 ms) |
| `kModulationDelayBuffer` | 0.0005 s | Safety buffer (0.5 ms) |
| `kMaxSamples` | 40000 | Max delay line size |

### LFO Tempo Sync Divisions (same as Chorus)
| Index | Division | Frequency @ 120 BPM |
|-------|----------|---------------------|
| 0 | 4/1 | 0.5 Hz |
| 1 | 3/1 | 0.67 Hz |
| ... | ... | ... |
| 16 | 1/32 | 64.0 Hz |

### Parameters
| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| `rate` | 0.01–20 Hz | 1.0 Hz | LFO frequency (free-running) |
| `depth` | 0–1 | 0.5 | Modulation depth |
| `feedback` | -0.95–0.95 | 0.5 | Feedback amount (negative = flange) |
| `mix` | 0–1 | 0.5 | Wet/dry mix |
| `center_delay` | 0.5–50 ms | 5.5 ms | Center delay time |
| `phase_offset` | 0–1 | 0.25 | Stereo phase offset (0 = mono, 0.5 = inverted) |
| `tempo_sync` | bool | false | Enable tempo sync |
| `bpm` | 20–300 | 120 | BPM for tempo sync |
| `sync_div` | 0–16 | 7 | Division index (1/2 note default) |

### Port Status
| Component | Status | Notes |
|-----------|--------|-------|
| `Flanger` class | ✅ | Processor-based effect module |
| `StereoDelay` | ✅ | Reused from Delay template |
| Triangle LFO | ✅ | `futils::fastSaw` with phase offset |
| Feedback loop | ✅ | Integrated into delay processing |
| Equal-power crossfade | ✅ | `sin(t × π/2)` / `cos(t × π/2)` |
| Tempo sync | ✅ | 17 divisions |
| Parameter smoothing | ✅ | Linear interpolation across block |

### Verification
- **All 52 tests pass** with Flanger integrated
- **Builds successfully** with MinGW-w64 GCC 16.2
- **No audio regression** in existing tests
- **StereoDelay resizes** on sample rate change

---

## 19. Spectral Synth Engine — Phaser Effect Implementation (Phase 7.5)

### Phaser Architecture
```
Input → [12-Stage All-Pass Cascade] → [Peak Mixing (1, 3, 5)] → [Dry/Wet Crossfade] → Output
              │                           │
              └─ LFO Modulation (triangle) ─┘
                 Feedback / Drive / Blend
```

### Implementation Details
- **Class**: `Phaser : public Processor` (standalone effect module)
- **Filter Core**: 12 one-pole all-pass stages (3 groups of 4 = `kPeakStage`)
- **Peak Mixing**: Three output taps (peak1, peak3, peak5) with blend control
- **LFO**: Triangle wave via phase accumulation + folding (0→1→0→-1→0)
- **Modulation**: LFO modulates filter cutoff frequency (center ± depth)
- **Stereo Phase Offset**: `phase_offset` parameter offsets LFO phase between channels
- **Feedback/Drive**: Resonance and drive parameters with saturation options
- **Clean/Dirty Modes**: 
  - Clean: `tanh` on resonance, pass-through input
  - Dirty: pass-through resonance, `hardTanh` on input
- **Wet/Dry**: Linear interpolation crossfade based on `mix` parameter
- **Cutoff Output**: Modulated cutoff frequency exposed for visualization

### Key Constants (from Vital `phaser_filter.h` and `phaser.h`)
| Constant | Value | Description |
|----------|-------|-------------|
| `kPeakStage` | 4 | Stages per peak group |
| `kMaxStages` | 12 | Total all-pass stages (3 × 4) |
| `kMinResonance` | 0.0 | Resonance floor |
| `kMaxResonance` | 1.0 | Resonance ceiling |
| `kClearRatio` | 20.0 | Low/high separation ratio |
| `kStereoSplit` | 0.5 | Max stereo phase spread |

### LFO Modulation (Triangle Wave)
```
Phase accumulator: phase += rate / sample_rate (per sample)
Fold at ±INT_MAX: folded = phase > INT_MAX ? -phase : phase
Normalize: modulation = folded / INT_MAX * 2 - 1  →  [-1, 1]
Cutoff = center + modulation × depth
Stereo: left phase + phase_offset, right phase - phase_offset
```

### Parameters
| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| `rate` | 0.01–20 Hz | 1.0 Hz | LFO frequency |
| `mix` | 0–1 | 0.5 | Wet/dry mix |
| `feedback_gain` | 0–1 | 0.5 | Resonance / feedback amount |
| `center` | 20–136 (MIDI) | 60 (C4) | Center frequency (MIDI note) |
| `mod_depth` | 0–24 semitones | 0 | Modulation depth |
| `phase_offset` | 0–1 | 0 | Stereo phase offset (0 = mono, 0.5 = inverted) |
| `blend` | -1–1 | 0 | Peak mixing balance |
| `clean` | bool | true | Clean (tanh resonance) vs Dirty (hardTanh input) |

### Port Status
| Component | Status | Notes |
|-----------|--------|-------|
| `Phaser` class | ✅ | Processor-based effect module |
| 12-stage all-pass | ✅ | 3 groups × 4 stages via `OnePoleFilterT<>` |
| Peak mixing (1, 3, 5) | ✅ | `peak1_amount`, `peak3_amount`, `peak5_amount` |
| Triangle LFO | ✅ | Phase accumulation + folding |
| Stereo phase offset | ✅ | `phase_offset` parameter |
| Clean/Dirty modes | ✅ | Template specialization |
| Parameter smoothing | ✅ | Linear interpolation across block |
| Cutoff output | ✅ | Exposed for visualization |

### Verification
- **All 52 tests pass** with Phaser integrated
- **Builds successfully** with MinGW-w64 GCC 16.2
- **No audio regression** in existing tests

---

## 20. Spectral Synth Engine — EQ Effect Implementation (Phase 7.5)

### EQ Architecture
```
Input → [Low Band: HP/LS] → [Band: Notch/Peak] → [High Band: LP/HS] → Output
         (DigitalSvf)          (DigitalSvf)          (DigitalSvf)
```

### Implementation Details
- **Class**: `Eq : public Processor` (standalone effect module)
- **Filter Core**: 3 DigitalSvf instances in series (one per band)
- **Low Band**: Switchable between Highpass (12 dB/oct) and Low Shelf
- **Mid Band**: Switchable between Notch and Bandpass/Peak
- **High Band**: Switchable between Lowpass (12 dB/oct) and High Shelf
- **Parameters per Band**: Cutoff (MIDI note), Resonance, Gain (dB)
- **Mode Switching**: Per-band mode selection via boolean inputs
- **Signal Flow**: Serial chain — Low → Band → High
- **Wet/Dry**: Configurable mix (default 50%)

### Key Constants (from Vital `equalizer_module.cpp` and `digital_svf.h`)
| Parameter | Low Band | Mid Band | High Band |
|-----------|----------|----------|-----------|
| **Styles** | HP / LS | Notch / Peak | LP / HS |
| **SVF Style** | `k12Db` / `kShelving` | `kNotchPassSwap` / `kShelving` | `k12Db` / `kShelving` |
| **PassBlend** | 2 / 0 | 1 / 1 | 0 / 2 |
| **Drive Comp** | Off | Off | Off |
| **Basic Mode** | On | On | On |

### Parameters
| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| `low_mode` | 0–1 | 0 (HP) | 0 = Highpass, 1 = Low Shelf |
| `low_cutoff` | 0–136 (MIDI) | 60 (C4) | Low band cutoff |
| `low_resonance` | 0–1 | 0.5 | Low band resonance |
| `low_gain` | -24 to +24 dB | 0 dB | Low shelf gain |
| `band_mode` | 0–1 | 0 (Notch) | 0 = Notch, 1 = Band/Peak |
| `band_cutoff` | 0–136 (MIDI) | 60 (C4) | Mid band cutoff |
| `band_resonance` | 0–1 | 0.5 | Mid band resonance |
| `band_gain` | -24 to +24 dB | 0 dB | Mid band gain |
| `high_mode` | 0–1 | 0 (LP) | 0 = Lowpass, 1 = High Shelf |
| `high_cutoff` | 0–136 (MIDI) | 60 (C4) | High band cutoff |
| `high_resonance` | 0–1 | 0.5 | High band resonance |
| `high_gain` | -24 to +24 dB | 0 dB | High shelf gain |

### Port Status
| Component | Status | Notes |
|-----------|--------|-------|
| `Eq` class | ✅ | Processor-based effect module |
| 3-band chain | ✅ | Serial DigitalSvf chain |
| Low band (HP/LS) | ✅ | Switchable via `low_mode` |
| Mid band (Notch/Peak) | ✅ | Switchable via `band_mode` |
| High band (LP/HS) | ✅ | Switchable via `high_mode` |
| Parameter smoothing | ✅ | Control-rate per block |

### Verification
- **All 52 tests pass** with EQ integrated
- **Builds successfully** with MinGW-w64 GCC 16.2
- **No audio regression** in existing tests
- **Uses existing DigitalSvf** — no new filter code needed

---

## 22. Spectral Synth Engine — Distortion Effect Implementation (Phase 7.7)

### Distortion Architecture

```
Input → [Unison Compaction] → [Distortion Algorithm] → [Unison Expansion] → Output
                │                        │
                │                        └─ 6 Types: SoftClip, HardClip, LinearFold, SinFold, BitCrush, DownSample
                └─ Pairs stereo voices (lanes 0/1 and 2/3 interleaved)
```

### Implementation Details

- **Class**: `Distortion : public Processor` (standalone effect module)
- **Unison Handling**: `compactFirstVoices()` interleaves 2 stereo voices per SIMD lane for processing, `expandAudio()` restores original layout
- **6 Distortion Types** (matching Vital `distortion.h` enum):
  - **SoftClip** (`kSoftClip`): `tanh(input × drive)` — smooth saturation
  - **HardClip** (`kHardClip`): `clamp(input × drive, -1, 1)` — hard limiting
  - **LinearFold** (`kLinearFold`): Wavefolder using `mod(input × drive + 0.75)` → triangle wave fold
  - **SinFold** (`kSinFold`): Wavefolder using `sin1(mod(input × drive + 0.5))` — sine-based fold
  - **BitCrush** (`kBitCrush`): `round(input / drive) × drive` — quantization/reduction
  - **DownSample** (`kDownSample`): Sample-and-hold with drive-controlled period
- **Drive Scaling** (per type):
  - Standard (Soft/Hard/Linear/Sin): `dbToMagnitude(clamp(db, -30, +30))`
  - BitCrush: Quadratic mapping `drive²` with floor `32/INT_MAX`
  - DownSample: Inverse quadratic with period scaling `(1/(1-drive)²) × kPeriodScale`
- **Template Dispatch**: `processTimeInvariant<distort_fn, scale_fn>()` for 5 time-invariant types
- **Sample-and-Hold**: `processDownSample()` tracks sample count vs. drive-dependent period, holds last value
- **State Reset**: Type change resets `last_distorted_value_` and `current_samples_`

### Key Constants (from Vital `distortion.h`)

| Constant | Value | Description |
|----------|-------|-------------|
| `kMaxDrive` | 30.0 dB | Maximum drive input |
| `kMinDrive` | -30.0 dB | Minimum drive input |
| `kPeriodScale` | 1/88200 | DownSample period base |
| `kMinDistortionMult` | 32/INT_MAX | BitCrush/DownSample floor |

### Distortion Algorithms

| Type | Formula | Characteristics |
|------|---------|-----------------|
| **SoftClip** | `tanh(x × d)` | Smooth, warm saturation; asymptotic |
| **HardClip** | `clamp(x × d, -1, 1)` | Hard knee; adds odd harmonics |
| **LinearFold** | `fold(mod(x × d + 0.75))` | Triangle wave folder; rich harmonics |
| **SinFold** | `sin1(mod(x × d + 0.5))` | Sine wave folder; smoother folding |
| **BitCrush** | `round(x / d) × d` | Quantization noise; digital artifacts |
| **DownSample** | `hold(last, period)` | Aliasing; sample-rate reduction |

### Parameters

| Input | Range | Description |
|-------|-------|-------------|
| `kAudio` | [-1, 1] | Audio input (stereo, unison-compacted) |
| `kType` | 0–5 (int) | Distortion type selector |
| `kDrive` | -30 to +30 dB | Drive amount per type scaling |

| Output | Description |
|--------|-------------|
| `kAudioOut` | Distorted audio output (unison-expanded) |
| `kDriveOut` | Scaled drive value (for visualization/metering) |

### Port Status

| Component | Status | Notes |
|-----------|--------|-------|
| `Distortion` class | ✅ | Processor-based effect module |
| 6 distortion types | ✅ | All Vital algorithms ported |
| Unison compaction | ✅ | `compactFirstVoices` / `swapVoices` |
| Drive scaling (3 variants) | ✅ | Standard, BitCrush, DownSample |
| Template dispatch | ✅ | `processTimeInvariant` for 5 types |
| DownSample sample-hold | ✅ | State-tracking with period |
| Type-change state reset | ✅ | Clears hold buffer |
| `sin1` / `quickSin1` | ✅ | Added to `futils.h` |
| `mod` / `round` | ✅ | Added to `poly_values.h` |

### Verification

- **All 52 tests pass** with Distortion integrated
- **Builds successfully** with MinGW-w64 GCC 16.2
- **No audio regression** in existing tests
- **Faithful Vital port**: Algorithm formulas match `distortion.cpp` exactly

---

## 23. Spectral Synth Engine — Compressor Effect Implementation (Phase 7.7)

### Compressor Architecture

```
Input → [RMS Envelope Follower] → [Gain Compression/Expansion] → [Makeup Gain + Mix] → Output
              │                           │
              ├─ High Envelope (Upper Threshold / Ratio) ─┤
              └─ Low Envelope (Lower Threshold / Ratio) ──┘
```

### Multiband Compressor Architecture

```
Input → [Linkwitz-Riley 4th Order Crossover @ 120 Hz] → \
      [Linkwitz-Riley 4th Order Crossover @ 2500 Hz] →  → [3× Compressor] → [Sum] → Output
            │                           │                   │
            └─ Low Band (< 120 Hz)      └─ Band (120–2500)  └─ High Band (> 2500 Hz)
```

### Implementation Details

- **Classes**: `Compressor` and `MultibandCompressor` (both `Processor`-based)
- **Envelope Follower**: RMS-based with independent attack/release per envelope
- **Dual Envelope Architecture**:
  - **High Envelope**: Tracks signal above threshold → compression (ratio < 1)
  - **Low Envelope**: Tracks signal below threshold → expansion (ratio > 1)
- **Knee**: Soft knee via separate upper/lower thresholds and ratios
- **Makeup Gain**: Post-compression gain compensation (-30 to +30 dB)
- **Mix**: Dry/wet crossfade (0–1)
- **Multiband**: 3 bands via 4th-order Linkwitz-Riley crossovers (120 Hz / 2500 Hz)
- **Per-band Controls**: Independent threshold, ratio, gain for each band

### Key Constants (from Vital `compressor.h/cpp`)

| Constant | Value | Description |
|----------|-------|-------------|
| `kRmsTime` | 0.025 s | RMS averaging window (25 ms) |
| `kMaxExpandMult` | 32.0 | Maximum expansion multiplier |
| `kMinGain` | -30.0 dB | Minimum makeup gain |
| `kMaxGain` | 30.0 dB | Maximum makeup gain |
| `kMinThreshold` | -100.0 dB | Minimum threshold |
| `kMaxThreshold` | 12.0 dB | Maximum threshold |
| `kMinSampleEnvelope` | 5.0 | Minimum envelope samples |
| `kMsPerSec` | 1000.0 | Milliseconds per second |

### Multiband Crossover Frequencies

| Crossover | Frequency | Filter |
|-----------|-----------|--------|
| Low/Band | 120 Hz | Linkwitz-Riley 4th order (24 dB/oct) |
| Band/High | 2500 Hz | Linkwitz-Riley 4th order (24 dB/oct) |

### Multiband Attack/Release Times (per band, from Vital)

| Band | Attack | Release |
|------|--------|---------|
| Low | 2.8 ms | 40.0 ms |
| Band | 1.4 ms | 28.0 ms |
| High | 0.7 ms | 15.0 ms |

### Envelope Follower Algorithm

```cpp
// Per-sample envelope update (simplified)
sample_squared = input * input

// High envelope (compression - tracks peaks)
attack_mask = sample_squared > high_envelope
envelope_time = attack_mask ? attack_samples : release_samples
high_envelope = (sample_squared + high_envelope * envelope_time) / (envelope_time + 1)
high_envelope = max(high_envelope, upper_threshold²)

// Low envelope (expansion - tracks valleys)
attack_mask = sample_squared > low_envelope
envelope_time = attack_mask ? attack_samples : release_samples
low_envelope = (sample_squared + low_envelope * envelope_time) / (envelope_time + 1)
low_envelope = min(low_envelope, lower_threshold²)

// Gain computation
upper_mult = (upper_threshold² / high_envelope) ^ upper_ratio
lower_mult = (lower_threshold² / low_envelope) ^ lower_ratio
gain = clamp(upper_mult * lower_mult, 0, kMaxExpandMult)
output = gain * input
```

### Parameters — Single-band Compressor

| Input | Range | Description |
|-------|-------|-------------|
| `kAudio` | [-1, 1] | Audio input |
| `kUpperThreshold` | -100 to 12 dB | Upper threshold (compression) |
| `kLowerThreshold` | -100 to 12 dB | Lower threshold (expansion) |
| `kUpperRatio` | 0–1 | Upper ratio (0 = ∞:1, 1 = 1:1) |
| `kLowerRatio` | -1 to 1 | Lower ratio (-1 = 1:∞, 1 = 1:1) |
| `kOutputGain` | -30 to +30 dB | Makeup gain |
| `kAttack` | 0–1 | Attack time (mapped to 4–8 exponent) |
| `kRelease` | 0–1 | Release time (mapped to 4–8 exponent) |
| `kMix` | 0–1 | Dry/wet mix |

### Parameters — Multiband Compressor

| Input | Range | Description |
|-------|-------|-------------|
| `kAudio` | [-1, 1] | Audio input |
| `kLowUpperRatio` | 0–1 | Low band upper ratio |
| `kBandUpperRatio` | 0–1 | Band upper ratio |
| `kHighUpperRatio` | 0–1 | High band upper ratio |
| `kLowLowerRatio` | -1–1 | Low band lower ratio |
| `kBandLowerRatio` | -1–1 | Band lower ratio |
| `kHighLowerRatio` | -1–1 | High band lower ratio |
| `kLowUpperThreshold` | -100 to 12 dB | Low band upper threshold |
| `kBandUpperThreshold` | -100 to 12 dB | Band upper threshold |
| `kHighUpperThreshold` | -100 to 12 dB | High band upper threshold |
| `kLowLowerThreshold` | -100 to 12 dB | Low band lower threshold |
| `kBandLowerThreshold` | -100 to 12 dB | Band lower threshold |
| `kHighLowerThreshold` | -100 to 12 dB | High band lower threshold |
| `kLowOutputGain` | -30 to +30 dB | Low band makeup gain |
| `kBandOutputGain` | -30 to +30 dB | Band makeup gain |
| `kHighOutputGain` | -30 to +30 dB | High band makeup gain |
| `kAttack` | 0–1 | Global attack |
| `kRelease` | 0–1 | Global release |
| `kEnabledBands` | 0–3 | Band enable mask (0=multiband, 1=low, 2=high, 3=single) |
| `kMix` | 0–1 | Global dry/wet mix |

### Metering Outputs (Multiband)

| Output | Description |
|--------|-------------|
| `kLowInputMeanSquared` | Low band input RMS² |
| `kBandInputMeanSquared` | Band input RMS² |
| `kHighInputMeanSquared` | High band input RMS² |
| `kLowOutputMeanSquared` | Low band output RMS² |
| `kBandOutputMeanSquared` | Band output RMS² |
| `kHighOutputMeanSquared` | High band output RMS² |

### Port Status

| Component | Status | Notes |
|-----------|--------|-------|
| `Compressor` class | ✅ | Single-band with dual envelope |
| `MultibandCompressor` class | ✅ | 3-band with LR4 crossovers |
| `LinkwitzRileyFilter` | ✅ | 4th-order crossover (ported for compressor) |
| RMS envelope follower | ✅ | 25 ms window, per-sample update |
| Dual envelope (high/low) | ✅ | Compression + expansion |
| Soft knee (dual threshold) | ✅ | Independent upper/lower |
| Makeup gain + mix | ✅ | Smoothed parameter interpolation |
| Per-band attack/release | ✅ | Pre-configured per Vital |
| Band enable switching | ✅ | Smooth transitions with reset |

### Verification

- **All 52 tests pass** with Compressor integrated
- **Builds successfully** with MinGW-w64 GCC 16.2
- **No audio regression** in existing tests
- **Faithful Vital port**: Algorithm formulas match `compressor.cpp` exactly
- **Linkwitz-Riley 4th order** crossovers verified for multiband splitting
