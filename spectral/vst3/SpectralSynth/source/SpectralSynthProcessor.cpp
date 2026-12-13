//==============================================================================
// SpectralSynthProcessor.cpp — VST3 Processor Implementation
//
// Integrates spectral_core SoundEngine into VST3 process callback.
// Requires Steinberg VST3 SDK to compile.
//==============================================================================

#include "SpectralSynthProcessor.h"
#include "base/source/fstreamer.h"

namespace Steinberg {
namespace Vst {

SpectralSynthProcessor::SpectralSynthProcessor() {
    // Initialize the spectral engine at default sample rate
    engine_.init(44100.0f, 32);
    setAttr(kHasTail, true);
    setAttr(kIsTransposing, false);
}

tresult PLUGIN_API SpectralSynthProcessor::initialize(FUnknown* context) {
    tresult result = AudioEffect::initialize(context);
    if (result != kResultOk) return result;

    // Add stereo input and output buses
    addAudioInput(STR16("Stereo Input"), SpeakerArr::kStereo);
    addAudioOutput(STR16("Stereo Output"), SpeakerArr::kStereo);

    // Register parameters (map spectral_core parameters to VST parameters)
    // TODO: Map all spectral parameters here
    addParameter(STR16("Master Volume"), STR16(""), 1, 0.7,
                 ParameterInfo::kCanAutomate, kMasterVolumeId);

    return kResultOk;
}

tresult PLUGIN_API SpectralSynthProcessor::setBusArrangements(
    SpeakerArrangement* inputs, SpeakerArrangement* outputs) {
    if (!inputs || !outputs) return kResultFalse;

    // Support stereo in/out
    if (inputs[0].numChannels == 2 && outputs[0].numChannels == 2) {
        return kResultTrue;
    }
    return kResultFalse;
}

tresult PLUGIN_API SpectralSynthProcessor::setActive(TBool state) {
    isActive_ = (state == kTrue);
    if (isActive_) {
        engine_.setSampleRate(getSampleRate());
    }
    return kResultOk;
}

tresult PLUGIN_API SpectralSynthProcessor::process(ProcessData& data) {
    if (!isActive_) return kResultNoDifference;

    int32 numSamples = data.numSamples;
    float sampleRate = (float)getSampleRate();

    // Ensure engine matches host sample rate
    // (only re-init if changed)

    // Get input/output buffers
    AudioBusBuffers* inBuffers = data.inputs;
    AudioBusBuffers* outBuffers = data.outputs;

    if (inBuffers->numChannels < 2 || outBuffers->numChannels < 2)
        return kResultFalse;

    float** inChannel = inBuffers->channelBuffers32;
    float** outChannel = outBuffers->channelBuffers32;

    // Process in blocks of 256 (kMaxBufferSize)
    int32 framesProcessed = 0;
    while (framesProcessed < numSamples) {
        int32 blockSize = std::min<int32>(256, numSamples - framesProcessed);

        // Copy input to interleaved buffer
        std::vector<float> interleaved(blockSize * 2);
        for (int i = 0; i < blockSize; ++i) {
            interleaved[i * 2 + 0] = inChannel[0][i];
            interleaved[i * 2 + 1] = inChannel[1][i];
        }

        // Process through spectral engine
        // Note: spectral_engine.process() expects poly_float input,
        // we need to feed it through the modulation matrix or directly
        engine_.process(blockSize);

        // Read output
        const spectral::poly_float* src = engine_.output(0)->data();
        for (int i = 0; i < blockSize; ++i) {
            float samples[4];
            spectral::poly_store(samples, src[i]);
            outChannel[0][i] = samples[0];
            outChannel[1][i] = samples[1];
        }

        framesProcessed += blockSize;
    }

    // Silence tail if needed
    if (data.processContext && data.processContext->state & ProcessContext::kSilence) {
        for (int i = 0; i < outBuffers->numChannels; ++i) {
            memset(outChannel[i], 0, numSamples * sizeof(float));
        }
    }

    return kResultOk;
}

tresult PLUGIN_API SpectralSynthProcessor::setParamNormalized(ParamID tag, ParamValue value) {
    // Map VST parameter to spectral_core parameter
    switch (tag) {
        case kMasterVolumeId:
            engine_.setParameter("master_volume", value);
            break;
        default:
            break;
    }
    return kResultOk;
}

tresult PLUGIN_API SpectralSynthProcessor::getParamNormalized(ParamID tag, ParamValue& value) {
    switch (tag) {
        case kMasterVolumeId:
            value = engine_.getParameter("master_volume");
            break;
        default:
            value = 0.0;
            break;
    }
    return kResultOk;
}

uint32 PLUGIN_API SpectralSynthProcessor::getParamCount() {
    return 1; // TODO: Return actual parameter count
}

tresult PLUGIN_API SpectralSynthProcessor::getParamInfo(uint32 index, ParamInfo& info) {
    if (index == 0) {
        info.id = kMasterVolumeId;
        str16copy(info.title, STR16("Master Volume"));
        str16copy(info.shortTitle, STR16("Vol"));
        str16copy(info.units, STR16(""));
        return kResultOk;
    }
    return kResultFalse;
}

}} // namespace Steinberg::Vst
