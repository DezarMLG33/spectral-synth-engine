# .vital Preset Format Specification

**Source**: `vital-upstream/src/common/load_save.cpp`  
**Format**: Plain JSON (UTF-8), **not compressed** or encoded at top level  
**Base64**: Used **only** for binary payloads inside `sample` and `wavetables` fields

---

## 1. Top-Level JSON Structure

```json
{
  "synth_version": "0.9.0",
  "preset_name": "My Preset",
  "author": "Author Name",
  "comments": "Description or notes",
  "preset_style": "Bass",          // from strings::kPresetStyleNames
  "macro1": "Filter Cutoff",       // macro display names
  "macro2": "Reverb Mix",
  "macro3": "",
  "macro4": "",
  "settings": { ... },
  "sample": { ... },               // optional, base64 PCM data
  "modulations": [ ... ],          // array of modulation connections
  "wavetables": [ ... ],           // 3 × WavetableCreator state
  "lfos": [ ... ]                  // 8 × LineGenerator state
}
```

### Version & Migration
- `synth_version`: Semantic version of Vital that saved the preset (e.g., `"0.9.0"`).
- On load, `LoadSave::updateFromOldVersion()` migrates older presets:
  - Version thresholds: `0.2.0` → `0.3.0` → `0.4.0` → `0.5.0` → `0.6.0` → `0.7.0` → `0.8.0` → `0.9.0`
  - Each migration step updates parameter names, adds defaults for new modules, remaps modulation destinations.

---

## 2. `settings` Object — All Control Values

**Key**: Parameter name (e.g., `"osc_1_wave_frame"`, `"filter_1_cutoff"`, `"modulation_1_amount"`)  
**Value**: Native parameter value (float for continuous, int for indexed — stored as JSON number)

All 794 expanded parameters (see `params/vital_parameters.json`) can appear here.  
Only controls **differing from default** are typically written, but full dumps include all.

### Special Keys in `settings`
| Key | Type | Description |
|-----|------|-------------|
| `"sample"` | object | If sample data embedded in preset (see §3) |
| `"modulations"` | array | Modulation connection list (see §4) |

---

## 3. `sample` Object (Embedded Audio)

```json
"sample": {
  "data": "BASE64_PCM16_LE_INTERLEAVED",
  "channels": 2,
  "sampleRate": 44100,
  "length": 88200
}
```
- `data`: Base64-encoded raw **PCM16 little-endian interleaved** samples.
- Converted to float internally by `LoadSave::convertPcmToFloatBuffer()`.
- If absent, sample module is empty.

---

## 4. `modulations` Array — Modulation Matrix

Each element:
```json
{
  "source": "lfo_1",           // source name (from mod_sources)
  "destination": "filter_1_cutoff",  // destination parameter name
  "amount": 0.5,               // -1.0 .. 1.0
  "power": 0.0,                // -10.0 .. 10.0 (curve exponent)
  "bipolar": 0,                // 0 or 1
  "stereo": 0,                 // 0 or 1
  "bypass": 0,                 // 0 or 1
  "line_mapping": {            // optional custom curve
    "points": [ ... ]          // LineGenerator point data
  }
}
```
- Max 64 connections (`kMaxModulationConnections`).
- Older presets (≤32) auto-expanded on load via version migration.

---

## 5. `wavetables` Array — 3 Oscillator Wavetable States

Each of the 3 oscillators stores a full `WavetableCreator` state:

```json
{
  "name": "My Wavetable",
  "frames": [                 // up to 257 frames (kNumOscillatorWaveFrames)
    { "data": "BASE64_PCM16_LE", "length": 2048, "phase": 0.0, "gain": 1.0 },
    ...
  ],
  "modifiers": [              // applied in order
    { "type": "wave_source", "params": { ... } },
    { "type": "phase", "params": { "amount": 0.5, ... } },
    { "type": "spectral", "params": { "morph_type": 2, "amount": 0.5 } },
    { "type": "slew", "params": { "amount": 0.3 } },
    { "type": "wavefolder", "params": { "drive": 2.0 } }
  ],
  "global_settings": {
    "pitch_0": 0,
    "pitch_1": 0,
    "pitch_2": 0,
    "pitch_3": 0,
    "unison_detune": 0.5,
    "unison_voices": 1,
    "stereo_spread": 1.0
  }
}
```
- Frame data (`data`): Base64 PCM16 little-endian, 2048 samples per frame (`kWaveformBits = 11` → `kWaveformSize = 2048`).
- `WavetableCreator` computes FFT-derived frequency amplitude tables (`kNumHarmonics = 1025`) on load.

---

## 6. `lfos` Array — 8 LineGenerator States

```json
[
  { "points": [ { "x": 0.0, "y": 0.0 }, { "x": 0.5, "y": 1.0 }, { "x": 1.0, "y": 0.0 } ], "type": "triangle" },
  ...
]
```
- Each LFO (`lfo_1`..`lfo_8`) stores its custom curve (points + type: `saw`, `triangle`, `sine`, `square`, `random`, `user`).
- `type` corresponds to `SynthLfo` sync/point modes.

---

## 7. Loading Flow (Reference: `LoadSave::loadPreset`)

```cpp
// 1. Read file as string
std::string json_str = file.loadFileAsString();

// 2. Parse JSON
json data = json::parse(json_str);

// 3. Migrate version if needed
std::string version = data["synth_version"];
if (compareVersionStrings(version, "0.9.0") < 0)
    updateFromOldVersion(data, version);

// 4. Decode base64 sample
if (data.contains("sample")) convertPcmToFloatBuffer(data["sample"], "data");

// 5. Decode wavetable frames
for (auto& wt : data["wavetables"])
    for (auto& frame : wt["frames"])
        if (frame.contains("data")) convertPcmToFloatBuffer(frame, "data");

// 6. Apply settings → SoundEngine controls
for (auto& [key, val] : data["settings"].items())
    if (engine.getControls().count(key))
        engine.getControls()[key]->set(val.get<float>());

// 7. Apply modulations
for (auto& mod : data["modulations"])
    engine.addModulationConnection(mod["source"], mod["destination"], ...);

// 8. Apply wavetables
for (int i = 0; i < 3; ++i)
    engine.getWavetable(i)->loadFromCreatorState(data["wavetables"][i]);

// 9. Apply LFO curves
for (int i = 0; i < 8; ++i)
    engine.getLfoSource(i)->loadLine(data["lfos"][i]);
```

---

## 8. Compatibility Notes for Spectral Engine

| Feature | Status | Notes |
|---------|--------|-------|
| Base parameters | ✅ | All 794 params in `vital_parameters.json` |
| Sample (PCM16 base64) | ✅ | `load_save.cpp` → `SampleSource` |
| Wavetable frames | ✅ | `WavetableCreator` + FFT amplitude tables |
| Modulation matrix | ✅ | 64 slots, full `line_mapping` support |
| LFO custom curves | ✅ | `LineGenerator` point data |
| Version migration | ✅ | Logic ported from `LoadSave::updateFromOldVersion` |
| Factory presets | ❌ | Not redistributable; test with user-provided presets |

---

## 9. Validation Tool

```bash
python tools/preset_analyzer.py preset.vital
```

Outputs:
- Detected `synth_version` and migration steps needed
- Active modules (which oscillators/filters are on)
- All non-default parameter values
- Modulation connections table
- Wavetable frame count, sample info
- Unknown/unmapped keys (future-proofing)
