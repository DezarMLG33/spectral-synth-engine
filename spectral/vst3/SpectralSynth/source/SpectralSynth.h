//==============================================================================
// SpectralSynth.h — VST3 SingleComponentEffect Implementation
//
// Unified processor + edit controller using Steinberg::Vst::SingleComponentEffect.
// Exposes 15 parameters from vital_parameters.json and routes MIDI/audio to spectral_core.
//==============================================================================

#pragma once

#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "public.sdk/source/vst/vstparameters.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/gui/iplugview.h"
#include "spectral/sound_engine.h"
#include <array>
#include <string>
#include <unordered_map>
#include <vector>
#include <cmath>
#include <filesystem>

namespace spectral {
namespace vst3 {
class SpectralEditor;
}
} // namespace spectral

namespace Steinberg {
namespace Vst {

// Parameter IDs (must match order in vital_parameters.json)
enum SpectralParamID : int32 {
    kParamVolume           = 0,
    kParamOsc1On           = 1,
    kParamOsc1Level        = 2,
    kParamOsc1Wavetable    = 3,
    kParamFilter1On        = 4,
    kParamFilter1Cutoff    = 5,
    kParamFilter1Resonance = 6,
    kParamFilter1Osc1Input = 7,
    kParamEnv1Attack       = 8,
    kParamEnv1Decay        = 9,
    kParamEnv1Sustain      = 10,
    kParamEnv1Release      = 11,
    kParamReverbOn         = 12,
    kParamReverbDryWet     = 13,
    kParamReverbDecay      = 14,
    kParamCount            = 15
};

// Parameter name strings (must match vital_parameters.json "name" field)
static constexpr const char* kParamNames[kParamCount] = {
    "volume",
    "osc_1_on",
    "osc_1_level",
    "osc_1_wavetable",
    "filter_1_on",
    "filter_1_cutoff",
    "filter_1_resonance",
    "filter_1_osc1_input",
    "env_1_attack",
    "env_1_decay",
    "env_1_sustain",
    "env_1_release",
    "reverb_on",
    "reverb_dry_wet",
    "reverb_decay_time"
};

// Parameter display names
static constexpr const char* kParamDisplayNames[kParamCount] = {
    "Volume",
    "Osc 1 On",
    "Osc 1 Level",
    "Osc 1 Wavetable",
    "Filter 1 On",
    "Filter 1 Cutoff",
    "Filter 1 Resonance",
    "Filter 1 Osc 1 Input",
    "Env 1 Attack",
    "Env 1 Decay",
    "Env 1 Sustain",
    "Env 1 Release",
    "Reverb On",
    "Reverb Dry/Wet",
    "Reverb Decay"
};

// Parameter units
static constexpr const char* kParamUnits[kParamCount] = {
    "dB",
    "",
    "",
    "",
    "",
    "semitones",
    "",
    "",
    "s",
    "s",
    "",
    "s",
    "",
    "",
    "s"
};

// Parameter step counts for discrete parameters
static constexpr int32 kParamStepCounts[kParamCount] = {
    0,  // volume - continuous
    1,  // osc_1_on - binary
    0,  // osc_1_level - continuous
    5,  // osc_1_wavetable - 6 values (0-5)
    1,  // filter_1_on - binary
    0,  // filter_1_cutoff - continuous
    0,  // filter_1_resonance - continuous
    1,  // filter_1_osc1_input - binary
    0,  // env_1_attack - continuous
    0,  // env_1_decay - continuous
    0,  // env_1_sustain - continuous
    0,  // env_1_release - continuous
    1,  // reverb_on - binary
    0,  // reverb_dry_wet - continuous
    0   // reverb_decay_time - continuous
};

// Parameter default normalized values (0.0 - 1.0)
static constexpr ParamValue kParamDefaults[kParamCount] = {
    1.0f,  // volume: 0 dB -> normalized 1.0
    0.0f,  // osc_1_on: Off
    0.5f,  // osc_1_level: ~0.707 quadratic -> ~0.5 normalized
    0.0f,  // osc_1_wavetable: Sin
    0.0f,  // filter_1_on: Off
    0.5f,  // filter_1_cutoff: 60 semitones (middle)
    0.5f,  // filter_1_resonance: 0.5 quadratic -> 0.5 normalized
    0.0f,  // filter_1_osc1_input: Off
    0.05f, // env_1_attack: 0.15s quartic -> ~0.05 normalized
    0.3f,  // env_1_decay: 1.0s quartic -> ~0.3 normalized
    1.0f,  // env_1_sustain: 1.0
    0.2f,  // env_1_release: 0.55s quartic -> ~0.2 normalized
    0.0f,  // reverb_on: Off
    0.0f,  // reverb_dry_wet: 0.0
    0.1f   // reverb_decay_time: 1.0s / 10.0 -> 0.1
};

class SpectralSynth : public SingleComponentEffect {
public:
    SpectralSynth();
    ~SpectralSynth() override;

    // --- IPluginBase ---
    tresult PLUGIN_API initialize(FUnknown* context) override;
    tresult PLUGIN_API terminate() override;

    // --- AudioEffect (IAudioProcessor) ---
    tresult PLUGIN_API setBusArrangements(SpeakerArrangement* inputs, int32 numIns,
                                           SpeakerArrangement* outputs, int32 numOuts) override;
    tresult PLUGIN_API setActive(TBool state) override;
    tresult PLUGIN_API setProcessing(TBool state) override;
    tresult PLUGIN_API setupProcessing(ProcessSetup& setup) override;
    tresult PLUGIN_API process(ProcessData& data) override;
    uint32 PLUGIN_API getTailSamples() override;

    // --- IComponent state ---
    tresult PLUGIN_API setState(IBStream* state) override;
    tresult PLUGIN_API getState(IBStream* state) override;

    // --- EditController (IEditController) ---
    tresult PLUGIN_API setComponentState(IBStream* state) override;
    // getComponentState is not in IEditController; use getState for controller state

    // --- Editor view ---
    IPlugView* PLUGIN_API createView(FIDString name) override;
    void attachEditor(spectral::vst3::SpectralEditor* editor) { editor_ = editor; }

    // --- Parameter handling (IEditController) ---
    tresult PLUGIN_API setParamNormalized(ParamID tag, ParamValue value) override;
    ParamValue PLUGIN_API getParamNormalized(ParamID tag) override;
    tresult PLUGIN_API getParamStringByValue(ParamID tag, ParamValue valueNormalized, String128 string) override;
    tresult PLUGIN_API getParamValueByString(ParamID tag, TChar* string, ParamValue& valueNormalized) override;

    // Internal helpers using our enum
    ParamValue plainToNormalized(int paramIndex, float plainValue) const;
    float normalizedToPlain(int paramIndex, ParamValue normalized) const;
    void updateEngineParameter(int paramIndex, ParamValue normalized);

    // --- Factory ---
    static FUnknown* createInstance(void*) { return static_cast<IAudioProcessor*>(new SpectralSynth()); }

private:
    // State serialization
    bool serializeState(IBStream* state, bool isControllerState);
    bool deserializeState(IBStream* state, bool isControllerState);

    // MIDI processing
    void processMidiEvents(ProcessData& data, int32 numSamples);

    // Get module directory (for loading resources)
    std::filesystem::path getModuleDirectory();

    spectral::SoundEngine engine_;
    bool active_ = false;
    bool processing_ = false;
    double sampleRate_ = 44100.0;
    int32 maxBlockSize_ = 256;
    int32 blockSize_ = 256;

    // Current normalized parameter values for state serialization
    std::array<ParamValue, kParamCount> paramValues_;

    // For parameter automation smoothing
    std::array<float, kParamCount> smoothedValues_;

    // Non-owning: the view releases itself through IPlugView::release().
    spectral::vst3::SpectralEditor* editor_ = nullptr;

    // Editorial repaint throttle for host-driven automation (audio thread only).
    static constexpr int kEditorRepaintBlocks = 12;
    int editorRepaintCountdown_ = kEditorRepaintBlocks;
};

}} // namespace Steinberg::Vst