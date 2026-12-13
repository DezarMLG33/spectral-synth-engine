//==============================================================================
// SpectralSynthProcessor.h — VST3 Processor Header
//
// Integrates the spectral_core SoundEngine with the VST3 process() callback.
// Requires Steinberg VST3 SDK.
//==============================================================================

#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"
#include "spectral/sound_engine.h"

namespace Steinberg {
namespace Vst {

class SpectralSynthProcessor : public AudioEffect {
public:
    SpectralSynthProcessor();
    ~SpectralSynthProcessor() override = default;

    // VST3 required methods
    tresult PLUGIN_API initialize(FUnknown* context) override;
    tresult PLUGIN_API setBusArrangements(Vst::SpeakerArrangement* inputs,
                                          Vst::SpeakerArrangement* outputs) override;
    tresult PLUGIN_API setActive(TBool state) override;
    tresult PLUGIN_API process(Vst::ProcessData& data) override;

    // Parameter handling
    tresult PLUGIN_API setParamNormalized(Vst::ParamID tag, Vst::ParamValue value) override;
    tresult PLUGIN_API getParamNormalized(Vst::ParamID tag, Vst::ParamValue& value) override;
    uint32 PLUGIN_API getParamCount() override;
    tresult PLUGIN_API getParamInfo(uint32 index, Vst::ParamInfo& info) override;

    // VST3 factory
    static FUnknown* createInstance(void*) { return new SpectralSynthProcessor(); }

private:
    spectral::SoundEngine engine_;
    bool isActive_ = false;
    int32 samplesPerBlock_ = 256;
};

}} // namespace Steinberg::Vst
