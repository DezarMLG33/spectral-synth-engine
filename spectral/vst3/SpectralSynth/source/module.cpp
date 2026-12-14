//==============================================================================
// module.cpp — VST3 Plugin Factory Entry Point
//
// Registers the SpectralSynth component using SingleComponentEffect.
// Uses valid UIDs and Steinberg SDK patterns.
//==============================================================================

#include "public.sdk/source/main/pluginfactory.h"
#include "SpectralSynth.h"
#include "pluginterfaces/base/funknown.h"

// {A1B2C3D4-E5F6-7890-ABCD-EF1234567890}
static const Steinberg::FUID kSpectralSynthProcessorUID
(0xA1B2C3D4, 0xE5F67890, 0xABCDEF12, 0x34567890);

// {B2C3D4E5-F6A7-8901-BCDE-F23456789012}
static const Steinberg::FUID kSpectralSynthControllerUID
(0xB2C3D4E5, 0xF6A78901, 0xBCDEF234, 0x56789012);

BEGIN_FACTORY("Spectral Synth Engine",
              "https://github.com/DezarMLG33/spectral-synth-engine",
              "mailto:contact@spectralsynth.engine",
              Steinberg::PFactoryInfo::kNoFlags)

    // Single component: processor + edit controller combined.
    // Categorisation matters: hosts (FL Studio included) read the subcategories
    // to decide "Generator vs Effect". A synthesiser must be "Instrument|Synth";
    // "Fx|Synth" is not a valid VST3 category and makes hosts load it as an effect.
    DEF_CLASS2(INLINE_UID_FROM_FUID(kSpectralSynthProcessorUID),
               Steinberg::PClassInfo::kManyInstances,
               kVstAudioEffectClass,
               "Spectral Synth",
               Vst::kDistributable,
               Vst::PlugType::kInstrumentSynth,
               "1.0.0",
               kVstVersionString,
               Steinberg::Vst::SpectralSynth::createInstance)

END_FACTORY