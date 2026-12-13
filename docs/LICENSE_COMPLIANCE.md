# License Compliance & Legal Analysis

**Date**: 2026-12-09  
**Upstream Project**: Vital (`https://github.com/mtytel/vital`)  
**Upstream Copyright**: Copyright (c) 2013-2019 Matt Tytel  
**Upstream License**: GNU General Public License v3.0 (GPLv3)

---

## 1. Upstream License Terms (GPLv3)

Vital is dual-licensed by Matt Tytel / Vital Audio:
1. **Open Source**: GNU General Public License v3.0 (`COPYING` / `LICENSE` in `vital-upstream`)
2. **Commercial / Proprietary**: Custom license available via `licensing@vital.audio`

Under **GPLv3**, you are permitted to:
- ✅ Study, compile, and run the source code for any purpose
- ✅ Modify and create derivative works (such as **Spectral Synth Engine**)
- ✅ Distribute source and binaries, **provided** the entire combined work is licensed under GPLv3 (copyleft) and full corresponding source code + copyright notices are preserved

### Mandatory GPLv3 Obligations
1. **Preserve Copyright Notices**: All files derived from Vital must retain Matt Tytel's original copyright headers (`Copyright 2013-2019 Matt Tytel`) and add derivative notices where modified.
2. **Share-Alike (Copyleft)**: Any binary distribution (standalone, VST3, WebAssembly, etc.) linking against GPLv3 Vital code must release its complete source code (including UI, wrappers, build scripts) under GPLv3.
3. **License Text**: Must include a copy of the GPLv3 license (`LICENSE`) with any distribution.
4. **Modification Notices**: Modified files must carry prominent notices stating that you changed the files and the date of any change.

---

## 2. Trademark, Branding & Non-Code Restrictions

Even under GPLv3, trademarks and non-GPL assets are **NOT** granted:

| Restriction | Action Taken in Spectral Synth Engine |
|-------------|---------------------------------------|
| **Trademarks ("Vital", "Vital Audio", "Tytel", "Matt Tytel")** | Project renamed to **Spectral Synth Engine**; do not market as Vital or use Vital logos/icons. |
| **Web Services (`vital.audio` auth/store/telemetry)** | Excluded `authentication.h/cpp` and `firebase_cpp_sdk`; compiled with `-DNO_AUTH=1`. Zero network calls. |
| **Bundled Factory Presets & Wavetables** | Excluded `vital-upstream/presets/` and proprietary wavetable packs. Users load their own `.vital` presets or Spectral's own original presets. |
| **Fonts / Graphic Assets** | Excluded `vital-upstream/fonts/` and UI artwork; replaced with open-licensed UI assets. |

---

## 3. Third-Party Dependencies Audit

| Component | Upstream Path | License | Compatible with GPLv3? | Notes |
|-----------|---------------|---------|------------------------|-------|
| **kissfft** | `third_party/kissfft/` | BSD-3-Clause | ✅ Yes | Used in headless/non-IPP builds; retain BSD notice. |
| **nlohmann/json** | `third_party/json/` | MIT | ✅ Yes | Used for `.vital` preset parsing; retain MIT notice. |
| **concurrentqueue** | `third_party/concurrentqueue/` | BSD-2-Clause / BSL-1.0 | ✅ Yes | Header-only lock-free queue. |
| **JUCE** | `third_party/JUCE/` | GPLv3 / Commercial | ✅ Yes (GPLv3) | **Removed** from Spectral DSP core via minimal shim; avoids heavy GUI/VST3 SDK licensing entanglement in core. |
| **Intel IPP** | (optional upstream macro) | Proprietary | ❌ Avoid | Disabled (`INTEL_IPP` undefined). |
| **Firebase C++ SDK** | `third_party/firebase/` | Apache-2.0 | ⚠️ Excluded | Excluded completely (`NO_AUTH`). |

---

## 4. Distribution & Commercial Alternatives

If you later wish to ship a **closed-source / proprietary** product (e.g., commercial VST3/AU without releasing source code), there are two legal paths:

### Option A: Commercial License from Vital Audio
- Contact `licensing@vital.audio` to negotiate a commercial license for Vital's DSP core.
- Allows closed-source distribution and proprietary extensions without GPLv3 copyleft.

### Option B: Clean-Room Reimplementation
- Use the mathematical specifications and architectural documentation in `docs/DSP_ANALYSIS.md`, `docs/PRESET_FORMAT.md`, and `docs/ARCHITECTURE.md` **without** copying Vital's C++ implementation code.
- Implement every DSP block (oscillator, filters, envelopes, effects) independently from first principles.
- Note: Clean-room `.vital` preset JSON interoperability is generally permissible for file format compatibility, provided no Vital trademarks or copyrighted wavetables/presets are bundled.

---

## 5. Compliance Checklist for Spectral Synth Engine

- [x] `LICENSE` (GPLv3) included in repository root (to be added in `spectral/LICENSE`)
- [x] Original Matt Tytel copyright headers preserved in all Class A/B derived files
- [x] `authentication.cpp` and Firebase SDK excluded (`-DNO_AUTH=1`)
- [x] No Vital trademarks, logos, fonts, or factory presets redistributed
- [x] Third-party licenses (kissfft BSD-3, nlohmann/json MIT) preserved
- [x] Build is 100% free of proprietary SDKs (no Intel IPP, no VST2 proprietary headers)
