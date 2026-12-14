# Spectral Synth Engine — Build Guide

## Overview
This document describes how to build the **Spectral Synth Engine** VST3 plugin from source on Windows using MinGW-w64, CMake, and Ninja.

## Prerequisites
| Tool | Version | Install command (winget) |
|------|---------|--------------------------|
| MinGW-w64 (WinLibs POSIX UCRT) | 16.2.0 | winget install BrechtSanders.WinLibs.POSIX.UCRT |
| CMake | 4.4.4 | winget install Kitware.CMake |
| Ninja | 1.12.1 | winget install Ninja-build.Ninja |
| VST3 SDK | 3.8.1 (build 84) | Manual download from Steinberg |

Ensure the tools are on your PATH:
`
C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin
C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\Kitware.CMake_Microsoft.Winget.Source_8wekyb3d8bbwe\cmake\bin
C:\Users\User\AppData\Local\Microsoft\WinGet\Packages\Ninja-build.Ninja_Microsoft.Winget.Source_8wekyb3d8bbwe
`

## Environment variable
Set VST3_SDK_PATH to the unpacked VST3 SDK root (the directory that contains public.sdk, pluginterfaces, ase, etc.):
`powershell
 = "C:\Users\User\Downloads\vst-sdk_3.8.1_build-84_2026-08-11\VST_SDK\vst3sdk"
`

## Configure
From the repository root:
`powershell
cd spectral/vst3/SpectralSynth
cmake -G "Ninja Multi-Config" -B build -S . -DVST3_SDK_PATH=
`

## Build
`powershell
cmake --build build --config Release --target SpectralSynth -j2
`

Outputs:
- uild/VST3/Release/Spectral Synth.vst3 — the installable plugin bundle.

## Install
FL Studio scans **only** C:\Program Files\Common Files\VST3\. Copy the bundle there (requires UAC elevation):
`powershell
 = "C:\Users\User\Documents\aplicacion rea\spectral\vst3\SpectralSynth\build\VST3\Release\Spectral Synth.vst3"
 = "C:\Program Files\Common Files\VST3\Spectral Synth.vst3"
Start-Process -Verb RunAs -FilePath "cmd.exe" -ArgumentList "/c robocopy "" "" /E /IS /IT /NFL /NDL /NJH /NJS & exit 0" -Wait
`

## Verify
Run the SDK validator against the installed bundle:
`powershell
cd build\bin\Release
.\validator.exe "C:\Program Files\Common Files\VST3\Spectral Synth.vst3"
`
Expected: Result: 47 tests passed, 0 tests failed

## Run in FL Studio
1. Close FL Studio.
2. Copy the bundle as shown above.
3. Open FL Studio → Plugin Manager → Find plugins → wait for scan → "Spectral Synth" appears under **Generators** (Instrument|Synth).
4. Add it to a channel → the native editor window (760×460, violet/green theme) opens.

## Editor Implementation Notes
The plugin provides a native Win32/GDI+ editor (SpectralEditor.h/.cpp, SpectralCanvas.h/.cpp) with:
- Fixed size 760×460, non-resizable.
- Palette: background #0F0D18, cards #18152A, accent #8B5CF6 (violet), indicator #34D399 (mint green).
- 15 parameters laid out across 6 cards: Oscillator 1, Filter 1, Envelope 1, Reverb, Master, Engine info.
- Interaction: vertical drag on knobs, double-click to reset, wheel for fine steps, toggles flip on click, wavetable choice cycles with left/right arrows.
- Host automation sync: parameter changes from the host repaint the editor at a throttled rate; editor changes call setParamNormalized + performEdit so the host records automation lanes.

## Troubleshooting
- **Validator fails with 64-bit processing not supported**: this is expected for 32-bit precision plugins; the validator only warns, it does not fail.
- **FL Studio loads it as an Effect**: ensure module.cpp uses Vst::PlugType::kInstrumentSynth (category Instrument|Synth). Delete stale Installed\Effects\...\Spectral Synth.fst from FL's plugin database.
- **DLL locked on install**: close FL Studio before copying.
- **Missing gdiplus.dll**: MinGW UCRT bundles it; the link is static (-static -static-libgcc -static-libstdc++).

## Dependencies
Runtime DLL imports (from objdump -p):
`
GDI32.dll, gdiplus.dll, KERNEL32.dll, ole32.dll, USER32.dll
`
All UCRT pi-ms-win-crt-*-l1-1-0.dll are resolved from the Windows system directory.
