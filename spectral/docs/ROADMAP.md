# Spectral Synth Engine — Roadmap

## Completed Phases

- **Phases 1–5**: Environment setup, Vital upstream clone (`636ca0e`), GPLv3 license audit, deep DSP analysis, headless reference build (`test_harness.exe` → `test_ref.wav`).
- **Phase 6**: Core library (`libspectral_core.a`) compiling cleanly with CMake + Ninja + GCC 16.2; 52/52 tests passing.
- **Phase 7.1 & 7.2**: `Voice` oscillator + `DigitalSvf` filter integration, `FormantFilter`, `FormantManager`, `SallenKeyFilter`, `CombFilter`.
- **Phase 7.3**: `Chorus`, `Flanger`, `Phaser` effects ported and passing tests.
- **Phase 7.4**: `EQ` 3-band parametric equalizer ported and passing tests.
- **Phase 7.5**: `Reverb` 16-channel FDN effect ported, integrated into `CMakeLists.txt`, and passing 52/52 tests.

---

## Upcoming Phases

### Phase 7.6 — Remaining Effect Modules (Current)
1. **Delay** (`delay.h/.cpp`): Stereo ping-pong / mono / mid-side delay with tempo sync and feedback filtering.
2. **Distortion** (`distortion.h/.cpp`): Multi-mode waveshaper (Soft Clip, Hard Clip, Linear Fold, Sine Fold, Bit Crush, Downsample) with pre/post filter.
3. **Compressor** (`compressor.h/.cpp`): Multiband upward/downward OTT-style dynamics processor + single-band compressor.
4. **Effect Chain Integration**: Wire `Chorus → Flanger → Phaser → EQ → Delay → Distortion → Compressor → Reverb` inside `SoundEngine` with reorderable routing.

### Phase 8 — Preset Compatibility & Audio Fidelity Verification
- Implement `.vital` / `.vitalbank` JSON preset parser & parameter mapper (`preset_loader.h/.cpp`).
- Validate against reserved assets: `808_Cowbell.vital` and `Lucy Blake 001.vitalbank`.
- Automated spectral/RMS/SNR comparison against `vital-upstream` reference renders.

### Phase 9 — Polyphony, MIDI & Modulation Matrix
- Full polyphonic voice allocation, legato/glide, MPE/pitch-bend/aftertouch.
- Complete LFOs, Envelopes, Random LFOs, Macro controls, and `ModulationConnectionProcessor`.

### Phase 10 — Standalone Application & VST3 Plugin
- JUCE-based standalone & VST3 wrapper around `libspectral_core.a` (strictly isolated from core DSP).
- Web UI / native UI integration.
- Complete remaining mandatory docs (`SOURCE_CODE_AUDIT.md`, `ARCHITECTURE.md`, `PRESET_FORMAT.md`, `COMPATIBILITY.md`, `LICENSE_COMPLIANCE.md`, `BUILD_GUIDE.md`, `TESTING.md`, `CHANGELOG.md`).
