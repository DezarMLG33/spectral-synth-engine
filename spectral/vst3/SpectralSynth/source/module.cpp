//==============================================================================
// SpectralSynthPlugin.cpp — VST3 Plugin Factory Entry Point
//
// This file registers the plugin with the VST3 host. It requires the Steinberg
// VST3 SDK to compile. Replace the include paths and class IDs with actual
// SDK values once the SDK is available.
//
// NOTE: This is a skeleton. Actual VST3 implementation requires the full SDK.
//==============================================================================

#include "public.sdk/source/main/pluginfactory.h"
#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ibstream.h"

// TODO: Replace with actual class IDs from Steinberg VST3 SDK
// These must be unique GUIDs registered with Steinberg
#define kSpectralSynthProcessorUID  Steinberg::Vst::PClassInfo::kManyChannel, \
    Steinberg::Vst::kDefaultVstFlags, \
    0xABCD1234, 0x5678, 0x9ABC, 0xDEF0, 0x1234, 0x5678, 0x9ABC, 0xDEF0

#define kSpectralSynthControllerUID Steinberg::Vst::PClassInfo::kManyChannel, \
    Steinberg::Vst::kDefaultVstFlags, \
    0xBCDE2345, 0x6789, 0xABCD, 0xEF01, 0x2345, 0x6789, 0xABCD, 0xEF01

#include "SpectralSynthProcessor.h"
#include "SpectralSynthController.h"

BEGIN_FACTORY_DEF ("Spectral Synth Engine",
                   "https://github.com/DezarMLG33/spectral-synth-engine",
                   "mailto:contact@spectralsynth.engine")

    // Plugin processor
    DEF_CLASS2 (INLINE_UID_FROM_FUID(kSpectralSynthProcessorUID),
                PClassInfo::kManyChannels,
                kVstAudioEffectClass,
                "Spectral Synth",
                Vst::kDistributable,
                Vst::PlugType::kInstrument,
                "Fx",
                "Spectral Synth Engine",
                FULL_VERSION_STR,
                kVstVersionString,
                Steinberg::Vst::createInstance)

    // Plugin controller
    DEF_CLASS2 (INLINE_UID_FROM_FUID(kSpectralSynthControllerUID),
                PClassInfo::kManyChannels,
                kVstComponentControllerClass,
                "Spectral Synth Controller",
                Vst::kDistributable,
                Vst::PlugType::kInstrument,
                "Fx",
                "Spectral Synth Engine",
                FULL_VERSION_STR,
                kVstVersionString,
                Steinberg::Vst::createInstance)

END_FACTORY
