# Spectral Synth Engine

Motor de sintetizador virtual desarrollado a partir del código GPLv3 de Vital (commit 636ca0e).

## Estructura
- spectral/ — Core DSP en C++ (sin JUCE), herramientas, tests y documentación técnica
- docs/ — Documentación completa: arquitectura, análisis DSP, cumplimiento de licencia, guía de compilación, roadmap y más

## Estado
- **52/52 tests pasando**
- Build con MinGW-w64 GCC 16.2 + CMake + Ninja
- Fases 1-7 completadas: motor DSP, filtros, efectos (Chorus, Flanger, Phaser, EQ, Reverb, Delay, Distortion, Compressor)

## Licencia
GPLv3. Ver docs/LICENSE_COMPLIANCE.md.
