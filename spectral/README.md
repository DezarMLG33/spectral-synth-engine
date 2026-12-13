# Spectral Synth Engine

Port fiel del motor DSP de **Vital** (GPLv3) a C++14 standalone, sin dependencias de JUCE. Diseñado para máxima fidelidad sonora, compatibilidad de presets `.vital`, y potencial VST3 futuro.

## Estado Actual

| Componente | Estado |
|------------|--------|
| **SIMD / Base** | ✅ `poly_float` (SSE2), `Processor` graph, `Value` smoothing |
| **Oscilador** | ✅ Wavetable 2048-sample, 257 frames, unison 1-16, phase distortion 9 tipos, spectral morph 10 tipos |
| **Filtros (8)** | ✅ Analog/Digital (SVF), Ladder (Moog), Diode (TB-303), Dirty, Sallen-Key, Comb/Flange, Formant, Phaser |
| **Moduladores** | ✅ ADHDSR envelopes (quartic), LFOs (sync/fade/stereo), Random LFOs (Perlin/S&H/Sine/Lorenz) |
| **Matriz Mod.** | ✅ 64 slots, bipolar/stereo/power/line_mapping |
| **Efectos (9)** | ✅ Chorus, Compressor, Delay, Distortion, EQ, Flanger, Phaser, Reverb (FDN), Filter FX |
| **Cadena FX** | ✅ Reordenable (12 permutaciones Vital) |
| **Motor** | ✅ `SoundEngine`, `VoiceHandler` (32 voces, MPE), `PresetLoader` |
| **Salida** | ✅ Decimator (IIR half-band), StereoEncoder, SmoothVolume, PeakMeter |
| **Tests** | ✅ Oscilador, Voz completa, comparación A/B |

## Estructura

```
spectral/
├── core/                    # Motor DSP principal
│   ├── include/spectral/    # Headers públicos
│   ├── src/                 # Implementaciones
│   ├── tests/               # Tests unitarios
│   └── CMakeLists.txt
├── params/
│   └── vital_parameters.json   # 794 parámetros expandidos + 32 string lookups
├── docs/                    # 11 documentos técnicos
├── upstream_ref/            # Build headless de Vital original (referencia A/B)
│   ├── shim/                # JuceHeader.h, tuning.h
│   └── test_harness.exe     # Renderiza test_ref.wav (saw A4 @ 44.1kHz)
└── tools/
    └── extract_parameters.py  # Genera vital_parameters.json desde Vital source
```

## Requisitos

- **Windows 10/11** (x64)
- **MinGW-w64 GCC 16.2+** (via `winget install BrechtSanders.WinLibs.POSIX.UCRT`)
- **CMake 3.20+** (via `winget install Kitware.CMake`)
- **Ninja** (via `winget install Ninja-build.Ninja`)
- **8 GB RAM** mínimo (compilar con `-j2`)

## Compilación Rápida

```powershell
# 1. Instalar herramientas (una sola vez, como Admin)
.\INSTALL_TOOLS.ps1

# 2. Reiniciar terminal, luego compilar
.\BUILD.bat
```

O manualmente:

```bash
cd spectral/core
cmake -G "Ninja" -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER="C:/mingw64/bin/g++.exe"
cmake --build build --config Release -j2
```

## Tests y Validación A/B

```bash
cd spectral/core/build

# Test oscilador (genera osc_test.wav)
./test_oscillator_main.exe

# Test voz completa (genera full_voice_test.wav)
./test_full_voice.exe

# Comparación A/B con Vital original
# 1. Ejecutar reference: upstream_ref/test_harness.exe -> test_ref.wav
# 2. Comparar espectros/RMS con Python:
python ../tools/audio_compare.py test_ref.wav osc_test.wav
```

**Métricas objetivo:**
- RMS difference < 0.1 dB
- Armónicos coincidentes (440, 880, 1320, 1760, 2200 Hz para saw A4)
- Zero-crossing rate match

## Cargar Presets `.vital`

```cpp
spectral::SoundEngine engine;
engine.init(44100.0f, 8);
engine.loadPreset("mi_preset.vital");  // JSON plano, sin compresión

// Tocar notas
engine.noteOn(60, 0.8f, 0);  // C4
engine.noteOn(64, 0.7f, 0);  // E4
engine.noteOn(67, 0.6f, 0);  // G4

// Render loop
while (rendering) {
    engine.process(256);  // 256 frames @ sample_rate
    float* out = engine.output(0)->data();  // stereo poly_float
}
```

## Parámetros Principales (desde `vital_parameters.json`)

| Prefijo | Módulo | Parámetros clave |
|---------|--------|------------------|
| `osc_N_` | Osciladores (1-3) | `on`, `level`, `wavetable`, `unison_voices`, `detune`, `distortion_*`, `spectral_morph_*` |
| `filter_N_` | Filtros (1,2,fx) | `on`, `cutoff`, `resonance`, `drive`, `model`, `style`, `osc1_input` |
| `env_N_` | Envolventes (1-6) | `attack`, `decay`, `sustain`, `release`, `*_power` |
| `lfo_N_` | LFOs (1-8) | `frequency`, `sync`, `tempo`, `fade_time`, `stereo` |
| `random_N_` | Random LFOs (1-4) | `style`, `frequency`, `sync` |
| `modulation_N_` | Matriz (1-64) | `source`, `destination`, `amount`, `power`, `bipolar` |
| `macro_N_` | Macros (1-4) | `value` |
| `volume` | Global | `volume` (dB) |

## Licencia

**GPLv3** - Derivado fiel de [Vital](https://github.com/mtytel/vital) por Matt Tytel.

⚠️ **Restricciones GPLv3:**
- Código fuente debe distribuirse con binarios
- No usar nombres "Vital", "Vital Audio", "Tytel", "Matt Tytel"
- No conectar a servicios web vital.audio
- No redistribuir factory presets de Vital

Ver `docs/LICENSE_COMPLIANCE.md` para alternativas (licencia comercial, clean-room).

## Documentación Técnica

| Documento | Descripción |
|-----------|-------------|
| `SOURCE_CODE_AUDIT.md` | Clasificación A–E de reutilización por archivo |
| `ARCHITECTURE.md` | Grafo de procesamiento, flujo SIMD, cadenas per-voice |
| `DSP_ANALYSIS.md` | Algoritmos: osciladores, 8 filtros, envolventes, LFOs, matriz, 9 FX |
| `PRESET_FORMAT.md` | Esquema JSON `.vital`, migraciones 0.2.0–0.9.0, base64 payloads |
| `LICENSE_COMPLIANCE.md` | Auditoría GPLv3, obligaciones, alternativas |
| `BUILD_GUIDE.md` | Compilación Windows/Linux/macOS, troubleshooting |
| `TESTING.md` | Metodología A/B, métricas, matriz de casos |
| `ROADMAP.md` | Fases, hitos, registro de riesgos |
| `COMPATIBILITY.md` | Matriz presets/parámetros/hosts/plataformas |
| `CHANGELOG.md` | Historial de cambios |

## Próximos Pasos (Roadmap)

1. **Completar implementaciones FX** (chorus, compressor, delay, distortion, eq, flanger, phaser, reverb FDN)
2. **Optimizar decimator** con coeficientes exactos de Vital
3. **Validación A/B completa** con preset de usuario
4. **Wrapper VST3** (JUCE o vst3sdk nativo)
5. **GUI** (web-based o nativa)

## Créditos

- **Vital** por Matt Tytel (GPLv3) - fuente de verdad para algoritmos y formato
- **kissfft** - FFT para wavetables
- **nlohmann/json** - parsing de presets

---

*Versión de backup creada: 2026-12-09*
*Commit Vital referenciado: 636ca0e (main)*