#pragma once

#include <cstdint>

namespace spectral {

constexpr int kNumLfos             = 8;
constexpr int kNumOscillators      = 3;
constexpr int kNumOscillatorWaveFrames = 257;
constexpr int kNumEnvelopes        = 6;
constexpr int kNumRandomLfos       = 4;
constexpr int kNumMacros           = 4;
constexpr int kNumFilters          = 2;
constexpr int kNumFormants         = 4;
constexpr int kMaxUnison           = 16;
constexpr int kMaxPolyphony        = 33;
constexpr int kMaxModulationConnections = 64;

constexpr int kWaveformBits = 11;
constexpr int kWaveformSize = 1 << kWaveformBits;
constexpr int kNumHarmonics = kWaveformSize / 2 + 1;

enum class FilterModel : int {
    kAnalog   = 0, kDirty = 1, kLadder = 2, kDigital = 3,
    kDiode    = 4, kFormant = 5, kComb = 6, kPhaser = 7,
    kNumFilterModels
};

enum class FilterStyle : int {
    k12dB = 0, k24dB = 1, kNotchBlend = 2, kNotchSpread = 3,
    kBandPassNotch = 4, kLowShelf = 5, kLowCut = 6,
    kComb = 7, kFlangePos = 8, kFlangeNeg = 9,
    kAOIE = 10, kAIUO = 11, kVocalTract = 12, kPhaserStyle = 13,
};

enum class EffectType : int {
    kChorus = 0, kCompressor = 1, kDelay = 2, kDistortion = 3,
    kEq = 4, kFilterFx = 5, kFlanger = 6, kPhaser = 7, kReverb = 8,
    kNumEffects
};

static constexpr int kNumEffects = 9;

enum class SourceDestination : int {
    kNone = 0, kEnv1 = 1, kEnv2 = 2, kEnv3 = 3, kEnv4 = 4, kEnv5 = 5, kEnv6 = 6,
    kLfo1 = 7, kLfo2 = 8, kLfo3 = 9, kLfo4 = 10, kLfo5 = 11, kLfo6 = 12,
    kLfo7 = 13, kLfo8 = 14, kRandom1 = 15, kRandom2 = 16, kRandom3 = 17, kRandom4 = 18,
    kMacro1 = 19, kMacro2 = 20, kMacro3 = 21, kMacro4 = 22,
    kVelocity = 23, kNote = 24, kModWheel = 25, kPitchWheel = 26,
    kAftertouch = 27, kSlide = 28, kLift = 29, kRandom = 30,
    kStereo = 31, kExpression = 32, kKeyTrack = 33,
    kAbsEnv1 = 34, kAbsEnv2 = 35, kAbsEnv3 = 36, kAbsEnv4 = 37, kAbsEnv5 = 38, kAbsEnv6 = 39,
    kAbsLfo1 = 40, kAbsLfo2 = 41, kAbsLfo3 = 42, kAbsLfo4 = 43, kAbsLfo5 = 44, kAbsLfo6 = 45,
    kAbsLfo7 = 46, kAbsLfo8 = 47, kAbsRandom1 = 48, kAbsRandom2 = 49, kAbsRandom3 = 50, kAbsRandom4 = 51,
    kAbsMacro1 = 52, kAbsMacro2 = 53, kAbsMacro3 = 54, kAbsMacro4 = 55,
    kAbsVelocity = 56, kAbsNote = 57, kAbsModWheel = 58, kAbsPitchWheel = 59,
    kAbsAftertouch = 60, kAbsSlide = 61, kAbsLift = 62, kAbsRandom = 63,
    kAbsStereo = 64, kAbsExpression = 65, kAbsKeyTrack = 66,
    kAudioIn = 67, kAudioInL = 68, kAudioInR = 69,
    kNumSourceDestinations
};

static constexpr int kNumSourceDestinations = 70;

enum class VoicePriority : int {
    kNewest = 0, kOldest = 1, kHighest = 2, kLowest = 3, kRoundRobin = 4, kNumVoicePriorities
};

enum class VoiceOverride : int {
    kKill = 0, kSteal = 1, kNumVoiceOverrides
};

enum class OscDistortionType : int {
    kNoDistortion = 0, kPhaseDistortion = 1, kPhaseDistortion2 = 2,
    kPhaseDistortion3 = 3, kPhaseDistortion4 = 4, kPhaseDistortionFold = 5,
    kPhaseDistortionFold2 = 6, kPhaseDistortionOdd = 7, kPhaseDistortionOddFold = 8,
    kNumDistortionTypes
};

enum class SpectralMorphType : int {
    kNoMorph = 0, kMorph = 1, kMorph2 = 2, kMorph3 = 3, kMorph4 = 4,
    kMorph5 = 5, kMorph6 = 6, kMorph7 = 7, kMorph8 = 8, kMorph9 = 9,
    kNumSpectralMorphTypes
};

enum class UnisonStackType : int {
    kUnison = 0, kCenterDrop12 = 1, kCenterDrop24 = 2, kOctave = 3,
    k2Octave = 4, kPowerChord = 5, k2PowerChord = 6,
    kMajorChord = 7, kMinorChord = 8, kHarmonics = 9, kOddHarmonics = 10,
    kNumUnisonStackTypes
};

enum class LfoSyncType : int {
    kFree = 0, kTempo = 1, kDotted = 2, kTriplet = 3, kKeytrack = 4, kNumSyncTypes
};

enum class RandomLfoStyle : int {
    kPerlin = 0, kSampleHold = 1, kSine = 2, kLorenz = 3, kNumStyles
};

enum class SvfStyle : int {
    kLowPass = 0, kHighPass = 1, kBandPass = 2, kNotch = 3,
    kPeak = 4, kLowShelf = 5, kHighShelf = 6
};

enum class LadderStyle : int { k12dB = 0, k24dB = 1 };

enum class CombStyle : int { kComb = 0, kPositiveFlange = 1, kNegativeFlange = 2 };

enum class FormantStyle : int { kAOIE = 0, kAIUO = 1, kVocalTract = 2 };

} // namespace spectral