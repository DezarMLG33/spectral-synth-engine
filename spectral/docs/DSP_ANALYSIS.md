# DSP Mathematical Analysis — Spectral Synth Engine

## Overview

All DSP modules use **128-bit SIMD** (`poly_float` = `__m128`, `poly_int` = `__m128i`) for 4-way parallel processing (2 stereo channels × 2 voices or 4 parallel FDN lines). All arithmetic uses IEEE-754 single precision with `-fno-fast-math` in tests for deterministic bit-exactness against Vital's reference.

---

## 1. Reverb (`spectral/core/include/spectral/reverb.h`, `reverb.cpp`)

### Architecture: 16-Channel Feedback Delay Network (FDN)

- **Network Size**: 16 delay lines (`kNetworkSize = 16`), organized as 4 SIMD containers (`kNetworkContainers = 4`, 4 lanes per container).
- **Pre-Filtering**:
  - Low-cut and high-cut 1-pole filters (`OnePoleFilterT<>`) before FDN injection.
  - Cutoff frequencies mapped via `futils::midiNoteToFrequency()` and `OnePoleFilterT<>::computeCoefficient()`.
- **Allpass Diffusers**:
  - 4×4 = 16 parallel allpass filters (`kAllpassDelays`), prime-like lengths scaled by `sample_rate_ / 44100`.
  - Feedback coefficient: `kAllpassFeedback = 0.6f`.
  - Circular buffer read via integer bitmask `allpass_mask_` (`readAllpass()`).
- **Feedback Delay Matrix**:
  - 16 fractional delay lines (`kFeedbackDelays`), prime-like lengths from 3120.73 to 11328.5 samples @ 44.1 kHz.
  - **4-point cubic/polynomial interpolation** (`getPolynomialInterpolationMatrix(t)`) via `readFeedback()`.
  - **Hadamard / Householder-style orthogonal mixing** across all 16 channels:
    - Sums rows via `poly_hadd_ps()` and `matrix::transpose()`, scattering energy uniformly without coloration.
- **Damping (Shelf Filters)**:
  - Per-channel low-shelf and high-shelf `OnePoleFilterT<>` (`low_shelf_filters_`, `high_shelf_filters_`).
  - Decay factor per channel computed from T60 (`kT60Amplitude = 0.001f`, -60 dB):
    $$g_i = 0.001^{\frac{\text{delay}_i}{\text{decay\_time} \cdot f_s}}$$
- **Chorus Modulation**:
  - Quadrature LFO (`chorus_phase_`) modulates feedback delay lengths (`kMaxChorusDrift`, `kChorusShiftAmount = 0.9f`) to break up metallic resonances.
- **Stereo Width & Pre-Delay**:
  - Input stereo delay (`StereoMemory`, `kMaxSampleRate`) with smooth quadratic delay-time interpolation (`sample_delay_increment_`).
  - Dry/wet equal-power crossfade (`futils::equalPowerFade`, `futils::equalPowerFadeInverse`).

### SIMD Implementation Notes (No Operator Overloads)
- `kAllpassDelays` initialized via `poly_int_make(v3, v2, v1, v0)` (lane order reversed for `__m128i`).
- `readFeedback()` uses `poly_sub`, `poly_floor`, `poly_to_int`, `poly_int_and`, `poly_int_splat`, and `getValueMatrix()`.
- `readAllpass()` uses `poly_int_splat`, `_mm_sub_epi32`, `poly_int_and`, `poly_int_store`, and `poly_make`.

---

## 2. Chorus (`chorus.h`, `chorus.cpp`)

- **Voices**: Up to 4 stereo voices (`kMaxVoices = 4`), each with its own `Memory` delay line (`kMaxDelay = 0.08s`).
- **Modulation**: Quadrature sine/cosine LFOs with phase offset per voice, depth up to `kMaxModulation = 0.03s`.
- **Filtering**: Pre/post 1-pole high-pass/low-pass filters.
- **Crossfade**: Equal-power dry/wet mix.

---

## 3. Flanger (`flanger.h`, `flanger.cpp`)

- **Delay**: `StereoDelay` modulated by tempo-synced or free-running LFO (`rate_hz_`, `tempo_sync_`, 17 rhythmic divisions).
- **Feedback**: Bidirectional feedback (`[-1, 1]`) with soft clipping / stability clamping.
- **Center Frequency**: `kCenter` mapped to delay time.

---

## 4. Phaser (`phaser.h`, `phaser.cpp`)

- **Allpass Chain**: 3 groups of 4 allpass stages (`kPeakStage = 4`, `kMaxStages = 12`) using `OnePoleFilterT<>`.
- **Peaks**: 1, 3, or 5 spectral notches/peaks controlled by `peak1_amount_`, `peak3_amount_`, `peak5_amount_`.
- **Feedback & Drive**: Nonlinear drive (`tanh`) in feedback path with low/high DC-blocking stages (`remove_lows_stage_`, `remove_highs_stage_`).

---

## 5. Parametric EQ (`eq.h`, `eq.cpp`)

- **Bands**: 3-band stereo EQ (Low, Mid, High) using `DigitalSvf` / biquad-equivalent state-variable filters.
- **Modes**: Shelf, Bell/Peak, Notch, Low-pass, High-pass per band.

---

## 6. Filters

- **`DigitalSvf`**: Zero-delay feedback (ZDF) state-variable filter with 12/24 dB/oct slopes, drive/saturation, morphing (LP → BP → HP → Notch).
- **`FormantFilter` + `FormantManager`**: Dual-formant vowel filter bank with X/Y morphing.
- **`SallenKeyFilter`**: Nonlinear 2-pole Sallen-Key analog-modeled filter with diode-style saturation.
- **`CombFilter`**: Fractional-delay comb filter with damped feedback for Karplus-Strong and resonant effects.

---

## 7. Poly SIMD Math (`poly_values.h`, `futils.h`)

- `poly_float` = raw `__m128`; `poly_int` = raw `__m128i` (POD, no C++ operator overloads to guarantee zero ABI/inlining overhead).
- Fast approximations: `futils::cos`, `futils::sin`, `futils::tanh`, `futils::exp`, `futils::pow`, `futils::equalPowerFade`, `futils::equalPowerFadeInverse`.
- Matrix operations (`matrix.h`): 4×4 `poly_float` transpose (`poly_transpose4`), row horizontal add (`poly_hadd_ps`), `multiplyAndSumRows`.
