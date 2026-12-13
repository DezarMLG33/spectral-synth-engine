# Spectral Synth VST3 Plugin

## Build Requirements

The VST3 wrapper requires the **Steinberg VST3 SDK**, which is not included
in this repository due to licensing restrictions.

### Setup

1. Download the VST3 SDK from Steinberg:
   https://developer.steinberg.com/display/vst3pl/Download+the+VST+3+SDK

2. Extract the SDK to a known location (e.g. `C:/vstsdk3`)

3. Set the `VST3_SDK_PATH` environment variable or pass it to CMake:
   ```powershell
   $env:VST3_SDK_PATH = "C:/vstsdk3"
   cmake -S spectral/vst3/SpectralSynth -B build/vst3 -G Ninja -DCMAKE_BUILD_TYPE=Release -DVST3_SDK_PATH=$env:VST3_SDK_PATH
   cmake --build build/vst3 -j2
   ```

### Build Output

The compiled `.vst3` bundle will be placed in:
```
build/vst3/SpectralSynth.vst3/Contents/x86_64-win/SpectralSynth.vst3
```

### Integration

The VST3 processor wraps `spectral::SoundEngine` from `spectral_core`:
- Audio input/output is routed through the engine's `process()` method
- Parameters are mapped from VST parameter IDs to spectral_core parameter names
- Sample rate and block size are synchronized with the host

### Notes

- This is a skeleton implementation. Full VST3 compliance requires:
  - Complete parameter mapping (all spectral_core parameters)
  - MIDI note on/off handling via `process()` context
  - Preset load/save via `setComponentState`/`getComponentState`
  - Proper tail handling and silence detection
  - Unicode string handling for VST3
