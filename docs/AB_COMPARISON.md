# Spectral Synth Engine — A/B Comparison Suite

Validates the spectral engine against the Vital reference build by rendering
identical presets through both engines and comparing audio output.

## Requirements
- `spectral_render.exe` (built from `spectral/core/src/spectral_render.cpp`)
- `test_ref.wav` (from Vital reference build `test_harness.exe`)
- Python 3 with `numpy` and `soundfile` (optional, for automated analysis)

## Presets Used for Comparison

| Preset | Description | RMS Target | Peak Freq |
|--------|-------------|------------|-----------|
| `Spectral_Bass.vital` | Sub-bass, sine wavetable | ~0.12 | 60-120 Hz |
| `Spectral_Lead.vital` | Bright saw lead, unison detune | ~0.15 | 200-800 Hz |
| `Spectral_Pad.vital` | Lush pad, slow attack | ~0.08 | 100-400 Hz |
| `Spectral_Pluck.vital` | Percussive pluck, fast decay | ~0.10 | 150-600 Hz |
| `Spectral_Kick.vital` | Synthesized kick drum | ~0.14 | 50-100 Hz |

## Manual Comparison Procedure

1. Render each preset with the spectral engine:
   ```powershell
   spectral_render.exe --preset presets/Spectral_Bass.vital --output bass_spectral.wav --duration 3.0 --note 36 --velocity 0.8
   spectral_render.exe --preset presets/Spectral_Lead.vital --output lead_spectral.wav --duration 3.0 --note 60 --velocity 0.8
   ```

2. Render the same preset through the Vital reference build (`test_harness.exe` from `vital-upstream/`).

3. Compare RMS, peak frequency, and spectral content between the two renders.

4. A preset passes if RMS is within ±15% and peak frequency matches within ±5%.

## Automated Analysis (Python)

```python
import numpy as np
import soundfile as sf

def compare_rms(file_a, file_b):
    a, sr = sf.read(file_a)
    b, sr = sf.read(file_b)
    rms_a = np.sqrt(np.mean(a**2))
    rms_b = np.sqrt(np.mean(b**2))
    diff_pct = abs(rms_a - rms_b) / rms_b * 100
    return rms_a, rms_b, diff_pct

# Example usage:
# rms_spec, rms_vital, diff = compare_rms("bass_spectral.wav", "bass_vital.wav")
# print(f"Spectral: {rms_spec:.4f}, Vital: {rms_vital:.4f}, Diff: {diff:.1f}%")
```

## Pass Criteria

| Metric | Threshold |
|--------|-----------|
| RMS difference | ≤ 15% |
| Peak frequency | ≤ 5% deviation |
| No NaN/Inf | Required |
| No clipping (> 0.98) | Required |

## Results Log

| Preset | RMS Diff | Peak Freq Diff | Status |
|--------|----------|----------------|--------|
| Spectral_Bass | TBD | TBD | Pending |
| Spectral_Lead | TBD | TBD | Pending |
| Spectral_Pad | TBD | TBD | Pending |
| Spectral_Pluck | TBD | TBD | Pending |
| Spectral_Kick | TBD | TBD | Pending |

## Notes
- `808_Cowbell.vital` and `Lucy Blake 001.vitalbank` are **reserved for Phase 8** and must NOT be used in this comparison per project rules.
- All presets in `presets/` are original compositions, not Vital factory presets.
