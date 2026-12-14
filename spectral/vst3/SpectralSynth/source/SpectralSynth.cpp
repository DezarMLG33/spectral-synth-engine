//==============================================================================
// SpectralSynth.cpp — VST3 SingleComponentEffect Implementation
//
// Unified processor + edit controller for the Spectral Synth Engine.
//==============================================================================

#include "SpectralSynth.h"
#include "SpectralEditor.h"
#include "base/source/fstreamer.h"
#include "base/source/fstring.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/base/fstrdefs.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include <algorithm>
#include <cstring>
#include <filesystem>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <dlfcn.h>
#endif

namespace Steinberg {
namespace Vst {

//------------------------------------------------------------------------------
// ASCII case-insensitive compare (portable; avoids platform-specific _stricmp)
//------------------------------------------------------------------------------
static bool asciiEqualsIgnoreCase(const char* a, const char* b)
{
    if (!a || !b) return false;
    while (*a && *b) {
        const unsigned char ca = static_cast<unsigned char>(*a);
        const unsigned char cb = static_cast<unsigned char>(*b);
        const unsigned char la = (ca >= 'A' && ca <= 'Z') ? static_cast<unsigned char>(ca + 32) : ca;
        const unsigned char lb = (cb >= 'A' && cb <= 'Z') ? static_cast<unsigned char>(cb + 32) : cb;
        if (la != lb) return false;
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

//------------------------------------------------------------------------------
// SpectralSynth constructor
//------------------------------------------------------------------------------
SpectralSynth::SpectralSynth()
    : SingleComponentEffect()
{
    // Initialize parameter values to defaults
    for (int i = 0; i < kParamCount; ++i) {
        paramValues_[i] = kParamDefaults[i];
        smoothedValues_[i] = kParamDefaults[i];
    }

    // Initialize spectral engine (sample rate will be set in setupProcessing)
    engine_.init(44100.0f, 32);
}

//------------------------------------------------------------------------------
// Destructor: make sure a still-open view no longer dereferences this object.
//------------------------------------------------------------------------------
SpectralSynth::~SpectralSynth()
{
    if (editor_) {
        editor_->detachOwner();
        editor_ = nullptr;
    }
}

//------------------------------------------------------------------------------
// EditController::createView
//------------------------------------------------------------------------------
IPlugView* PLUGIN_API SpectralSynth::createView(FIDString name)
{
    if (name && std::strcmp(name, ViewType::kEditor) != 0)
        return nullptr;

    // FObject starts with refCount == 1; the host releases the view.
    auto* view = new spectral::vst3::SpectralEditor(this);
    editor_ = view;
    return view;
}

//------------------------------------------------------------------------------
// IPluginBase::initialize
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::initialize(FUnknown* context)
{
    tresult result = SingleComponentEffect::initialize(context);
    if (result != kResultOk) return result;

    // Add stereo output bus (instrument)
    addAudioOutput(STR16("Stereo Output"), SpeakerArr::kStereo);

    // Add event input for MIDI
    addEventInput(STR16("MIDI Input"), 1);

    // Load parameter definitions from bundle Resources
    // The JSON file is copied there by CMake POST_BUILD command
    std::filesystem::path moduleDir = getModuleDirectory();
    if (!moduleDir.empty()) {
        // Bundle structure: Contents/<arch>/ -> Resources/ is at Contents/Resources/
        std::filesystem::path resourcesDir = moduleDir.parent_path() / "Resources";
        std::filesystem::path paramsPath = resourcesDir / "vital_parameters.json";
        if (std::filesystem::exists(paramsPath)) {
            engine_.loadParameters(paramsPath.string());
        }
    }

    // Register parameters
    for (int i = 0; i < kParamCount; ++i) {
        ParameterInfo info;
        info.id = i;
        
        // Use UString for proper UTF-16 string assignment
        Steinberg::UString(info.title, USTRINGSIZE(info.title)).assign(kParamDisplayNames[i]);
        Steinberg::UString(info.shortTitle, USTRINGSIZE(info.shortTitle)).assign(kParamDisplayNames[i]);
        Steinberg::UString(info.units, USTRINGSIZE(info.units)).assign(kParamUnits[i]);
        
        info.stepCount = kParamStepCounts[i];
        info.defaultNormalizedValue = kParamDefaults[i];
        info.flags = ParameterInfo::kCanAutomate;
        if (kParamStepCounts[i] > 0) {
            info.flags |= ParameterInfo::kIsList;
        }
        parameters.addParameter(info);
    }

    return kResultOk;
}

//------------------------------------------------------------------------------
// IPluginBase::terminate
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::terminate()
{
    return SingleComponentEffect::terminate();
}

//------------------------------------------------------------------------------
// AudioEffect::setBusArrangements
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::setBusArrangements(SpeakerArrangement* inputs, int32 numIns, SpeakerArrangement* outputs, int32 numOuts)
{
    // We only support stereo output (instrument)
    if (numOuts == 1 && outputs[0] == SpeakerArr::kStereo) {
        // Accept any input arrangement (including empty for pure instrument)
        if (numIns == 0 || (numIns == 1 && inputs[0] == SpeakerArr::kStereo)) {
            return kResultTrue;
        }
    }
    return kResultFalse;
}

//------------------------------------------------------------------------------
// AudioEffect::setActive
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::setActive(TBool state)
{
    active_ = (state != 0);
    if (active_) {
        // Update engine sample rate
        engine_.setSampleRate(static_cast<float>(sampleRate_));
        // Re-apply current parameter values (engine is already initialized in constructor)
        for (int i = 0; i < kParamCount; ++i) {
            updateEngineParameter(i, paramValues_[i]);
        }
    }
    return kResultOk;
}

//------------------------------------------------------------------------------
// AudioEffect::setProcessing
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::setProcessing(TBool state)
{
    processing_ = (state != 0);
    return kResultOk;
}

//------------------------------------------------------------------------------
// AudioEffect::setupProcessing
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::setupProcessing(ProcessSetup& setup)
{
    sampleRate_ = setup.sampleRate;
    maxBlockSize_ = setup.maxSamplesPerBlock;
    blockSize_ = std::min<int32>(maxBlockSize_, 256); // Cap at 256 for our engine

    if (active_) {
        engine_.setSampleRate(static_cast<float>(sampleRate_));
    }

    return kResultOk;
}

//------------------------------------------------------------------------------
// AudioEffect::process
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::process(ProcessData& data)
{
    if (!active_ || !processing_) {
        return kResultOk;
    }

    // Handle parameter changes from automation
    if (data.inputParameterChanges) {
        int32 numParams = data.inputParameterChanges->getParameterCount();
        for (int32 i = 0; i < numParams; ++i) {
            IParamValueQueue* queue = data.inputParameterChanges->getParameterData(i);
            if (queue) {
                ParamValue value;
                int32 sampleOffset;
                // Use the last point in the block
                int32 numPoints = queue->getPointCount();
                if (numPoints > 0 && queue->getPoint(numPoints - 1, sampleOffset, value) == kResultOk) {
                    int32 paramId = queue->getParameterId();
                    if (paramId >= 0 && paramId < kParamCount) {
                        paramValues_[paramId] = value;
                        updateEngineParameter(paramId, value);

                        // Keep the controller-side Parameter object in sync so an open
                        // editor reflects host automation instead of a stale value.
                        if (Parameter* parameter = parameters.getParameter(paramId))
                            parameter->setNormalized(value);

                        // Repaint at a low rate; posting from the audio thread is safe.
                        if (editor_) {
                            if (--editorRepaintCountdown_ <= 0) {
                                editorRepaintCountdown_ = kEditorRepaintBlocks;
                                editor_->invalidateFromHost();
                            }
                        }
                    }
                }
            }
        }
    }

    // Process MIDI events
    processMidiEvents(data, data.numSamples);

    // Get output buffers.
    // Hosts legitimately call process() with zero audio buffers / zero samples purely to
    // flush parameter changes (VST3 "parameters flush"). That is a valid call: succeed
    // without touching audio.
    AudioBusBuffers* outBuffers = data.outputs;
    if (!outBuffers || data.numOutputs <= 0 || data.numSamples <= 0 ||
        outBuffers[0].numChannels <= 0 || !outBuffers[0].channelBuffers32) {
        return kResultOk;
    }

    float** outChannels = outBuffers[0].channelBuffers32;
    const int32 outChannelCount = std::min<int32>(2, outBuffers[0].numChannels);
    int32 numSamples = data.numSamples;

    // Process in chunks of blockSize_ (max 256)
    int32 framesProcessed = 0;
    while (framesProcessed < numSamples) {
        int32 chunkSize = std::min<int32>(blockSize_, numSamples - framesProcessed);

        // Update engine sample rate if changed (shouldn't happen during process but safe)
        engine_.setSampleRate(static_cast<float>(sampleRate_));

        // Process through spectral engine
        engine_.process(chunkSize);

        // Read stereo output from engine
        // engine_.output(0) returns the main stereo Output
        const spectral::poly_float* src = engine_.output(0)->data();

        // Engine outputs 4 lanes (poly_float), we need first 2 (stereo)
        // Use aligned stack array for poly_store
        alignas(16) float samples[4];

        for (int i = 0; i < chunkSize; ++i) {
            spectral::poly_store(samples, src[i]);
            outChannels[0][framesProcessed + i] = samples[0]; // Left
            if (outChannelCount > 1) {
                outChannels[1][framesProcessed + i] = samples[1]; // Right
            }
        }

        framesProcessed += chunkSize;
    }

    return kResultOk;
}

//------------------------------------------------------------------------------
// AudioEffect::getTailSamples
//------------------------------------------------------------------------------
uint32 PLUGIN_API SpectralSynth::getTailSamples()
{
    return 0; // kNoTail
}

//------------------------------------------------------------------------------
// IComponent::setState (processor state)
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::setState(IBStream* state)
{
    if (!state) return kResultFalse;

    // Read parameter count
    int32 savedCount = 0;
    if (state->read(&savedCount, sizeof(savedCount)) != kResultOk) return kResultFalse;
    if (savedCount != kParamCount) return kResultFalse; // Version mismatch

    // Read parameter values
    for (int i = 0; i < kParamCount; ++i) {
        ParamValue value = 0;
        if (state->read(&value, sizeof(value)) != kResultOk) return kResultFalse;
        paramValues_[i] = value;
    }

    // Apply to engine if active
    if (active_) {
        for (int i = 0; i < kParamCount; ++i) {
            updateEngineParameter(i, paramValues_[i]);
        }
    }

    return kResultOk;
}

//------------------------------------------------------------------------------
// IComponent::getState (processor state)
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::getState(IBStream* state)
{
    if (!state) return kResultFalse;

    // Write parameter count
    int32 count = kParamCount;
    if (state->write(&count, sizeof(count)) != kResultOk) return kResultFalse;

    // Write parameter values
    for (int i = 0; i < kParamCount; ++i) {
        if (state->write(&paramValues_[i], sizeof(ParamValue)) != kResultOk) return kResultFalse;
    }

    return kResultOk;
}

//------------------------------------------------------------------------------
// IEditController::setComponentState (controller state - presets)
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::setComponentState(IBStream* state)
{
    // For SingleComponentEffect, controller state == processor state
    return setState(state);
}


//------------------------------------------------------------------------------
// Parameter conversion: plain value -> normalized [0,1]
//------------------------------------------------------------------------------
ParamValue SpectralSynth::plainToNormalized(int paramIndex, float plainValue) const
{
    // Get parameter definition from vital_parameters.json equivalent
    // We hardcode the ranges here for speed (could load from JSON at init)
    switch (paramIndex) {
        case kParamVolume:           // -80 to 0 dB
            return std::clamp((plainValue + 80.0f) / 80.0f, 0.0f, 1.0f);
        case kParamOsc1On:           // 0 or 1
            return plainValue > 0.5f ? 1.0f : 0.0f;
        case kParamOsc1Level:        // 0 to 1 (quadratic scale)
            return std::sqrt(std::clamp(plainValue, 0.0f, 1.0f));
        case kParamOsc1Wavetable:    // 0 to 5
            return std::clamp(plainValue / 5.0f, 0.0f, 1.0f);
        case kParamFilter1On:        // 0 or 1
            return plainValue > 0.5f ? 1.0f : 0.0f;
        case kParamFilter1Cutoff:    // 8 to 136 semitones (MIDI note range)
            return std::clamp((plainValue - 8.0f) / 128.0f, 0.0f, 1.0f);
        case kParamFilter1Resonance: // 0 to 1 (quadratic)
            return std::sqrt(std::clamp(plainValue, 0.0f, 1.0f));
        case kParamFilter1Osc1Input: // 0 or 1
            return plainValue > 0.5f ? 1.0f : 0.0f;
        case kParamEnv1Attack:       // 0 to 2.37842 (quartic)
            return std::pow(std::clamp(plainValue / 2.37842f, 0.0f, 1.0f), 0.25f);
        case kParamEnv1Decay:        // 0 to 2.37842 (quartic)
            return std::pow(std::clamp(plainValue / 2.37842f, 0.0f, 1.0f), 0.25f);
        case kParamEnv1Sustain:      // 0 to 1
            return std::clamp(plainValue, 0.0f, 1.0f);
        case kParamEnv1Release:      // 0 to 2.37842 (quartic)
            return std::pow(std::clamp(plainValue / 2.37842f, 0.0f, 1.0f), 0.25f);
        case kParamReverbOn:         // 0 or 1
            return plainValue > 0.5f ? 1.0f : 0.0f;
        case kParamReverbDryWet:     // 0 to 1
            return std::clamp(plainValue, 0.0f, 1.0f);
        case kParamReverbDecay:      // 0 to 10 seconds
            return std::clamp(plainValue / 10.0f, 0.0f, 1.0f);
        default:
            return 0.0f;
    }
}

//------------------------------------------------------------------------------
// Parameter conversion: normalized [0,1] -> plain value
//------------------------------------------------------------------------------
float SpectralSynth::normalizedToPlain(int paramIndex, ParamValue normalized) const
{
    float n = static_cast<float>(std::clamp(normalized, 0.0, 1.0));
    switch (paramIndex) {
        case kParamVolume:
            return n * 80.0f - 80.0f;
        case kParamOsc1On:
            return n > 0.5f ? 1.0f : 0.0f;
        case kParamOsc1Level:
            return n * n; // quadratic
        case kParamOsc1Wavetable:
            return n * 5.0f;
        case kParamFilter1On:
            return n > 0.5f ? 1.0f : 0.0f;
        case kParamFilter1Cutoff:
            return n * 128.0f + 8.0f;
        case kParamFilter1Resonance:
            return n * n; // quadratic
        case kParamFilter1Osc1Input:
            return n > 0.5f ? 1.0f : 0.0f;
        case kParamEnv1Attack:
            return std::pow(n, 4.0f) * 2.37842f; // quartic
        case kParamEnv1Decay:
            return std::pow(n, 4.0f) * 2.37842f;
        case kParamEnv1Sustain:
            return n;
        case kParamEnv1Release:
            return std::pow(n, 4.0f) * 2.37842f;
        case kParamReverbOn:
            return n > 0.5f ? 1.0f : 0.0f;
        case kParamReverbDryWet:
            return n;
        case kParamReverbDecay:
            return n * 10.0f;
        default:
            return 0.0f;
    }
}

//------------------------------------------------------------------------------
// Update engine parameter from normalized value
//------------------------------------------------------------------------------
void SpectralSynth::updateEngineParameter(int paramIndex, ParamValue normalized)
{
    float plainValue = normalizedToPlain(paramIndex, normalized);
    const char* paramName = kParamNames[paramIndex];
    engine_.setParameter(paramName, plainValue);
}

//------------------------------------------------------------------------------
// EditController::setParamNormalized
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::setParamNormalized(ParamID tag, ParamValue value)
{
    if (tag >= static_cast<ParamID>(kParamCount)) return kResultFalse;

    value = std::clamp(value, 0.0, 1.0);

    // Keep the parameter objects owned by EditController in sync so the host
    // sees consistent state, then mirror into our own table and the engine.
    SingleComponentEffect::setParamNormalized(tag, value);
    paramValues_[tag] = value;

    if (active_) {
        updateEngineParameter(static_cast<int>(tag), value);
    }

    // Repaint the editor when the host (not the editor) changes a value.
    if (editor_) {
        editor_->invalidateFromHost();
    }

    return kResultOk;
}

//------------------------------------------------------------------------------
// EditController::getParamNormalized
//------------------------------------------------------------------------------
ParamValue PLUGIN_API SpectralSynth::getParamNormalized(ParamID tag)
{
    if (tag >= static_cast<ParamID>(kParamCount)) return 0.0;
    return paramValues_[tag];
}

//------------------------------------------------------------------------------
// EditController::getParamStringByValue
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::getParamStringByValue(ParamID tag, ParamValue valueNormalized, String128 string)
{
    if (tag >= static_cast<ParamID>(kParamCount)) return kResultFalse;

    float plain = normalizedToPlain(static_cast<int>(tag), valueNormalized);
    char buf[32];

    switch (tag) {
        case kParamVolume:
            snprintf(buf, sizeof(buf), "%.1f dB", plain);
            break;
        case kParamOsc1On:
        case kParamFilter1On:
        case kParamFilter1Osc1Input:
        case kParamReverbOn:
        {
            const char* str = (plain > 0.5f ? "On" : "Off");
            Steinberg::UString(string, 128).assign(str);
            return kResultOk;
        }
        case kParamOsc1Wavetable: {
            static const char* waves[] = {"Sin", "Sat Sin", "Tri", "Sq", "Pulse", "Saw"};
            int idx = static_cast<int>(std::round(plain));
            idx = std::clamp(idx, 0, 5);
            Steinberg::UString(string, 128).assign(waves[idx]);
            return kResultOk;
        }
        case kParamFilter1Cutoff:
            snprintf(buf, sizeof(buf), "%.0f st", plain);
            break;
        case kParamFilter1Resonance:
        case kParamOsc1Level:
        case kParamReverbDryWet:
        case kParamEnv1Sustain:
            snprintf(buf, sizeof(buf), "%.2f", plain);
            break;
        case kParamEnv1Attack:
        case kParamEnv1Decay:
        case kParamEnv1Release:
            snprintf(buf, sizeof(buf), "%.3f s", plain);
            break;
        case kParamReverbDecay:
            snprintf(buf, sizeof(buf), "%.1f s", plain);
            break;
        default:
            snprintf(buf, sizeof(buf), "%.3f", plain);
            break;
    }

    // Convert to UTF-16 using UString
    Steinberg::UString(string, 128).fromAscii(buf);
    return kResultOk;
}

//------------------------------------------------------------------------------
// EditController::getParamValueByString
//------------------------------------------------------------------------------
tresult PLUGIN_API SpectralSynth::getParamValueByString(ParamID tag, TChar* string, ParamValue& valueNormalized)
{
    if (tag >= static_cast<ParamID>(kParamCount)) return kResultFalse;

    // Convert UTF-16 to ASCII for parsing using UString
    char buf[128];
    Steinberg::UString(string, -1).toAscii(buf, 128);

    const int paramIndex = static_cast<int>(tag);

    // Discrete parameters are displayed as text by getParamStringByValue; accept that
    // text back so normalized <-> string conversion round-trips.
    if (tag == kParamOsc1On || tag == kParamFilter1On || tag == kParamFilter1Osc1Input ||
        tag == kParamReverbOn) {
        if (asciiEqualsIgnoreCase(buf, "On"))  { valueNormalized = 1.0; return kResultOk; }
        if (asciiEqualsIgnoreCase(buf, "Off")) { valueNormalized = 0.0; return kResultOk; }
    }
    if (tag == kParamOsc1Wavetable) {
        static const char* waves[] = {"Sin", "Sat Sin", "Tri", "Sq", "Pulse", "Saw"};
        for (int i = 0; i < 6; ++i) {
            if (asciiEqualsIgnoreCase(buf, waves[i])) {
                valueNormalized = plainToNormalized(paramIndex, static_cast<float>(i));
                return kResultOk;
            }
        }
    }

    float plain = 0.0f;
    if (sscanf(buf, "%f", &plain) == 1) {
        valueNormalized = plainToNormalized(paramIndex, plain);
        return kResultOk;
    }
    return kResultFalse;
}

//------------------------------------------------------------------------------
// Process MIDI events from input event bus
//------------------------------------------------------------------------------
void SpectralSynth::processMidiEvents(ProcessData& data, int32 numSamples)
{
    if (!data.inputEvents) return;

    int32 numEvents = data.inputEvents->getEventCount();
    for (int32 i = 0; i < numEvents; ++i) {
        Event e;
        if (data.inputEvents->getEvent(i, e) != kResultOk) continue;

        if (e.type == Event::kNoteOnEvent) {
            int note = e.noteOn.pitch;
            float velocity = e.noteOn.velocity / 127.0f; // 0-127 -> 0-1
            int channel = e.noteOn.channel;

            // Note: tuning and portamento not yet handled
            engine_.noteOn(note, velocity, channel, 0);
        }
        else if (e.type == Event::kNoteOffEvent) {
            int note = e.noteOff.pitch;
            float velocity = e.noteOff.velocity / 127.0f;
            int channel = e.noteOff.channel;

            engine_.noteOff(note, velocity, channel);
        }
        else if (e.type == Event::kPolyPressureEvent) {
            int note = e.polyPressure.pitch;
            float pressure = e.polyPressure.pressure;
            int channel = e.polyPressure.channel;

            engine_.polyPressure(note, channel, pressure);
        }
        else if (e.type == Event::kNoteExpressionValueEvent) {
            // MPE / Note Expression
            int32 noteId = e.noteExpressionValue.noteId;
            int32 type = e.noteExpressionValue.typeId;
            float value = static_cast<float>(e.noteExpressionValue.value);

            // NoteExpressionValueEvent doesn't have channel - use noteId to track voice
            // For MPE, each note typically has its own channel; we'll use 0 for now
            int channel = 0;

            switch (type) {
                case Steinberg::Vst::kVolumeTypeID:
                    engine_.mpePitchBend(channel, value, 0);
                    break;
                case Steinberg::Vst::kTuningTypeID:
                    engine_.mpeSlide(channel, value, 0);
                    break;
                // Additional note expression types can be added here
            }
        }
        else if (e.type == Event::kDataEvent) {
            // Only MIDI SysEx is supported in this SDK version
            if (e.data.type == Steinberg::Vst::DataEvent::kMidiSysEx) {
                // Handle MIDI SysEx if needed
            }
        }
    }
}

//------------------------------------------------------------------------------
// Get module directory (platform-specific)
//------------------------------------------------------------------------------
// Static helper for GetModuleHandleEx
#ifdef _WIN32
static void GetModuleDirectoryHelper() {}
#endif

std::filesystem::path SpectralSynth::getModuleDirectory()
{
#ifdef _WIN32
    // Get module handle from a static function's address in this DLL
    HMODULE hModule = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCWSTR)&GetModuleDirectoryHelper, &hModule)) {
        wchar_t path[MAX_PATH];
        DWORD len = GetModuleFileNameW(hModule, path, MAX_PATH);
        if (len > 0 && len < MAX_PATH) {
            return std::filesystem::path(path).parent_path();
        }
    }
#else
    // Linux/macOS: use dladdr
    Dl_info info;
    if (dladdr((void*)&GetModuleDirectoryHelper, &info) && info.dli_fname) {
        return std::filesystem::path(info.dli_fname).parent_path();
    }
#endif
    return {};
}

}} // namespace Steinberg::Vst