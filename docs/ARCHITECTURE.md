# System Architecture — Spectral Synth Engine

---

## 🏗️ High-Level Architecture

Spectral Synth Engine adopts Vital's modular, SIMD-accelerated processor graph architecture (`Processor` / `ProcessorRouter` / `SynthModule`), decoupled from JUCE and host-specific code.

```
┌──────────────────────────────────────────────────────────────────────┐
│                         HOST / FRONTEND                              │
│   CLI Renderer │ Standalone App │ VST3/CLAP (future) │ WebSocket UI  │
└───────────────────────────────────┬──────────────────────────────────┘
                                    │ MIDI, Parameters, Preset JSON
┌───────────────────────────────────▼──────────────────────────────────┐
│                     SPECTRAL SYNTH ENGINE CORE                       │
│                                                                      │
│  ┌────────────────────────────────────────────────────────────────┐  │
│  │                       SoundEngine                              │  │
│  │  • Parameter Registry (794 controls)                           │  │
│  │  • Oversampling Control (1x / 2x / 4x / 8x)                    │  │
│  │  • Modulation Connection Bank (64 slots)                       │  │
│  └──────────────┬───────────────────────────────┬─────────────────┘  │
│                 │                               │                    │
│  ┌──────────────▼──────────────┐ ┌──────────────▼─────────────────┐  │
│  │     SynthVoiceHandler       │ │     ReorderableEffectChain     │  │
│  │  (Polyphonic, up to 32 v.)  │ │  (Global, Stereo, 9 Effects)   │  │
│  │                             │ │                                │  │
│  │  Voice Allocation & MPE     │ │  • Chorus      • Phaser        │  │
│  │  ┌───────────────────────┐  │ │  • Compressor  • Reverb        │  │
│  │  │ ProducersModule       │  │ │  • Delay       • EQ            │  │
│  │  │  • Osc 1, 2, 3 (WT)   │  │ │  • Distortion  • Filter FX     │  │
│  │  │  • Sample (Audio/Noise)│ │ │  • Flanger                     │  │
│  │  └──────────┬────────────┘  │ └──────────────┬─────────────────┘  │
│  │             ▼               │                │                    │
│  │  ┌───────────────────────┐  │                ▼                    │
│  │  │ FiltersModule         │  │  ┌───────────────────────────────┐  │
│  │  │  • Filter 1 (8 models)│  │  │ Output Stage                  │  │
│  │  │  • Filter 2 (8 models)│  │  │  • Decimator (polyphase)      │  │
│  │  └──────────┬────────────┘  │  │  • StereoEncoder              │  │
│  │             ▼               │  │  • SmoothVolume               │  │
│  │  ┌───────────────────────┐  │  │  • PeakMeter & Hard Clamp     │  │
│  │  │ Modulators (per voice)│  │  └───────────────────────────────┘  │
│  │  │  • 6x Envelopes       │  │                                     │
│  │  │  • 8x LFOs            │  │                                     │
│  │  │  • 4x Random LFOs     │  │                                     │
│  │  └───────────────────────┘  │                                     │
│  └─────────────────────────────┘                                     │
└──────────────────────────────────────────────────────────────────────┘
```

---

## 🔄 Processor Graph & SIMD Data Flow

### 1. `poly_float` & `poly_int` (4-Lane SIMD)
- Every audio and control buffer operates on `poly_float` (4 × `float32`, SSE2 `__m128`).
- **Voice Pairing**: 2 stereo voices fit in one 4-lane `poly_float`:
  - Lanes `[0, 1]` = Voice A (Left, Right)
  - Lanes `[2, 3]` = Voice B (Left, Right)
  - Alternatively for mono-per-voice or unison processing, lanes store 2 stereo channels or 4 parallel oscillators.
- **Buffer Contract** (`processor.h`):
  - `kMaxBufferSize = 128` samples (at 1× base rate)
  - `kMaxOversample = 8` → maximum internal buffer = `1024` `poly_float`s per `process()` call.
  - Buffers are 16-byte aligned for SSE2 vectorization.

### 2. Signal Graph (`Processor` & `ProcessorRouter`)
- **`Processor`**: Base DSP node with `Input*` slots and `Output*` buffers.
  - Supports control-rate (`isControlRate() == true`: 1 sample per block) and audio-rate (`isControlRate() == false`: `num_samples` per block).
- **`Output`**: Owns a `poly_float buffer[kMaxBufferSize]` and tracks `trigger_value` / `trigger_offset` for sample-accurate note triggers.
- **`ProcessorRouter`**: Topological dependency-sorted DAG of `Processor`s. Automatically resolves execution order from `plug()` connections.
- **`SynthModule`**: High-level `ProcessorRouter` subclass that creates controls (`Value`, `SmoothValue`), registers `mod_sources` / `mod_destinations`, and connects modulation switches (`ValueSwitch`).

---

## 🎛️ Voice Architecture (`SynthVoiceHandler`)

### Polyphony & Voice Allocation
- Up to `kMaxPolyphony - 1 = 32` simultaneous voices (`Voice` objects), plus sustained/stealing logic.
- Voice priority modes (`VoiceHandler::VoicePriority`):
  - `Newest`, `Oldest`, `Highest`, `Lowest`, `RoundRobin` (default)
- Voice override modes: `Kill`, `Steal`

### Per-Voice Signal Chain
1. **Note / Pitch**: MIDI Note + Pitch Bend + Portamento (`PortamentoSlope`) + Legato (`LegatoFilter`) → `bent_midi_`.
2. **Modulators**:
   - `env_1`..`env_6`: `env_1` is hard-wired as the voice amplitude envelope (unless bypassed/re-routed); `env_2`..`env_6` are free modulation sources.
   - `lfo_1`..`lfo_8`: Per-voice or global synced LFOs backed by shared `LineGenerator` shapes.
   - `random_1`..`random_4`: Perlin, S&H, Sine, Lorenz attractor.
   - Note velocity, keytrack, aftertouch, slide (MPE), lift (MPE), stereo note index.
3. **Producers (`ProducersModule`)**:
   - `osc_1`, `osc_2`, `osc_3`: `OscillatorModule` → `SynthOscillator` (wavetable + unison + phase distortion + spectral morph).
   - `sample`: `SampleModule` → `SampleSource` (audio file / noise generator).
   - Routing per producer (`destination` parameter): Filter 1, Filter 2, Dual Filter, Direct Out, or specific Effect tap.
4. **Voice Filters (`FiltersModule`)**:
   - `filter_1` & `filter_2`: Selectable inputs (`osc1`, `osc2`, `osc3`, `sample`, `filter` cross-routing for serial/parallel topologies).
   - Each runs one of 8 filter models (`Analog`, `Dirty`, `Ladder`, `Digital`, `Diode`, `Formant`, `Comb`, `Phaser`).
5. **Voice Output**: Summed into `VoiceHandler::accumulateOutputs()` with `env_1` amplitude gating and voice-level `voice_amplitude` / `voice_tune`.

---

## 🌊 Global Signal Chain (`SoundEngine`)

```
SynthVoiceHandler (oversampled)
    │
    ▼
ReorderableEffectChain (oversampled or base rate depending on effect)
    │  Order controlled by `effect_chain_order` (factorial permutation index 0..362879)
    │  9 Effects: chorus, compressor, delay, distortion, eq, filter_fx, flanger, phaser, reverb
    ▼
output_total_
    │
    ▼ (if oversampling > 1)
Decimator (halfband IIR cascade: 8x -> 4x -> 2x -> 1x)
    │
    ▼
StereoEncoder (stereo_routing, stereo_mode: Spread / Rotate)
    │
    ▼
SmoothVolume (`volume` parameter, square-root scaled dB -> linear)
    │
    ▼
PeakMeter -> Hard Clamp [-1, 1] -> output(0)
```

---

## 🔗 Modulation Matrix Architecture

- **Max Connections**: `64` (`kMaxModulationConnections`)
- **Sources** (`mod_sources`):
  - `env_1`..`env_6`
  - `lfo_1`..`lfo_8`
  - `random_1`..`random_4`
  - `macro_control_1`..`macro_control_4`
  - `pitch_wheel`, `mod_wheel`
  - MIDI note sources: `note`, `note_in_octave`, `velocity`, `aftertouch`, `slide`, `lift`, `random`, `stereo`
- **Destinations** (`mod_destinations`): Any continuous/indexed control registered in `SynthModule` (including other modulation slots' `amount`!).
- **Per-Slot Controls**:
  - `modulation_N_amount` `[-1.0, 1.0]`
  - `modulation_N_power` `[-10.0, 10.0]` (curve exponent)
  - `modulation_N_bipolar` `{0, 1}`
  - `modulation_N_stereo` `{0, 1}` (inverts right channel sign)
  - `modulation_N_bypass` `{0, 1}`
  - `line_mapping`: Optional custom `LineGenerator` remap curve (in `.vital` JSON `modulations` array).

---

## 🧩 Threading & Real-Time Safety Model

- **Audio Thread**: Lock-free processing inside `SoundEngine::process(num_samples)`. No heap allocations during `process()`. Pre-allocated buffers and lookup tables.
- **Control Thread**: Updates `Value` / `SmoothValue` atomically or via lock-free queue; `updateAllModulationSwitches()` updates modulation routing flags safely.
- **Wavetable / Sample Updates**: `Wavetable::postProcess()` computes FFTs and mipmapped `frequency_amplitudes_` off the audio thread, then swaps buffers cleanly.
