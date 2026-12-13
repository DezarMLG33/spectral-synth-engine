//==============================================================================
// SpectralSynthController.cpp — VST3 Controller Implementation
//==============================================================================

#include "SpectralSynthController.h"
#include "base/source/fstreamer.h"

namespace Steinberg {
namespace Vst {

SpectralSynthController::SpectralSynthController() {}

tresult PLUGIN_API SpectralSynthController::initialize(FUnknown* context) {
    tresult result = EditController::initialize(context);
    if (result != kResultOk) return result;

    // Parameters are registered in the processor, they are automatically
    // available to the controller via the component.
    return kResultOk;
}

tresult PLUGIN_API SpectralSynthController::setComponentState(IBStream* state) {
    // Read parameter values from saved state
    return kResultOk;
}

tresult PLUGIN_API SpectralSynthController::getComponentState(IBStream* state) {
    // Write parameter values to saved state
    return kResultOk;
}

}} // namespace Steinberg::Vst
