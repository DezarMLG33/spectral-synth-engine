//==============================================================================
// SpectralSynthController.h — VST3 Controller Header
//
// Handles parameter state and UI communication for the VST3 plugin.
//==============================================================================

#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"

namespace Steinberg {
namespace Vst {

class SpectralSynthController : public EditController {
public:
    SpectralSynthController();
    ~SpectralSynthController() override = default;

    tresult PLUGIN_API initialize(FUnknown* context) override;
    tresult PLUGIN_API setComponentState(IBStream* state) override;
    tresult PLUGIN_API getComponentState(IBStream* state) override;

    static FUnknown* createInstance(void*) { return new SpectralSynthController(); }

private:
};

}} // namespace Steinberg::Vst
