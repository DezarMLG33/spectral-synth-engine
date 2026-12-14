#include "spectral/sound_engine.h"
#include "spectral/parameter_registry.h"
#include "spectral/preset_loader.h"
#include "spectral/sample_source.h"
#include "spectral/common.h"
#include <algorithm>

namespace spectral {

SoundEngine::SoundEngine() {
    decimator = std::make_unique<Decimator>();
    stereo_encoder = std::make_unique<StereoEncoder>();
    smooth_volume = std::make_unique<SmoothVolume>();
    peak_meter = std::make_unique<PeakMeter>();
    sample_source = std::make_unique<SampleSource>();
    preset_loader = std::make_unique<PresetLoader>(this);
    param_registry = ParameterRegistry();
}

SoundEngine::~SoundEngine() {
    main_output.free();
}

void SoundEngine::init(float sample_rate, int /*max_polyphony*/) {
    this->sample_rate = sample_rate;
    voice_handler.setSampleRate(sample_rate);
    // effect_chain.setSampleRate(sample_rate);

    for (int i = 0; i < 3; ++i) {
        wavetables[i].loadDefaultWavetable();
        wavetables[i].postProcess(440.0f);
    }

    // Connect wavetable 0 to oscillators in all voices
    // The voice handler will need to know about the wavetables
    voice_handler.setWavetables(wavetables);

    param_registry.loadFromFile("spectral/params/vital_parameters.json");
    param_registry.createControls(controls);

    decimator->setOversample(oversample);
    main_output.resize(kMaxBufferSizeOS);
    oversampled_buffer = make_aligned_unique<poly_float>(kMaxBufferSizeOS);
}

void SoundEngine::setSampleRate(float sr) {
    sample_rate = sr;
    voice_handler.setSampleRate(sr);
    // effect_chain.setSampleRate(sr);
    decimator->setOversample(oversample);
}

void SoundEngine::setOversampleAmount(int amt) {
    oversample = clamp(amt, 1, 8);
    voice_handler.setOversampleAmount(amt);
    // effect_chain.setOversampleAmount(amt);
    decimator->setOversample(amt);
}

void SoundEngine::checkOversampling() {}

void SoundEngine::setBpm(float bpm) {
    voice_handler.setBpm(bpm);
}

void SoundEngine::noteOn(int note, float velocity, int channel, int portamento_time) {
    voice_handler.noteOn(note, velocity, channel, portamento_time);
}

void SoundEngine::noteOff(int note, float velocity, int channel) {
    voice_handler.noteOff(note, velocity, channel);
}

void SoundEngine::pitchBend(int channel, float value) {
    voice_handler.pitchBend(channel, value);
}

void SoundEngine::channelPressure(int /*channel*/, float /*value*/) {}
void SoundEngine::polyPressure(int /*note*/, int /*channel*/, float /*value*/) {}
void SoundEngine::controlChange(int /*channel*/, int /*cc*/, float /*value*/) {}
void SoundEngine::mpeNoteOn(int note, float velocity, int channel, int /*zone*/) { noteOn(note, velocity, channel); }
void SoundEngine::mpeNoteOff(int note, int channel, int /*zone*/) { noteOff(note, 0, channel); }
void SoundEngine::mpePitchBend(int channel, float value, int /*zone*/) { pitchBend(channel, value); }
void SoundEngine::mpePressure(int /*channel*/, float /*value*/, int /*zone*/) {}
void SoundEngine::mpeSlide(int /*channel*/, float /*value*/, int /*zone*/) {}
void SoundEngine::mpeLift(int /*channel*/, float /*value*/, int /*zone*/) {}

void SoundEngine::setParameter(const std::string& name, float value) {
    auto it = controls.find(name);
    if (it != controls.end()) it->second->set(value);
    voice_handler.setParameter(name, value);
}

float SoundEngine::getParameter(const std::string& name) const {
    auto it = controls.find(name);
    return (it != controls.end()) ? it->second->get() : 0.0f;
}

void SoundEngine::setParameters(const std::unordered_map<std::string, float>& params) {
    for (const auto& [name, value] : params) {
        setParameter(name, value);
    }
}

void SoundEngine::process(int num_frames) {
    int os_frames = num_frames * oversample;
    if (os_frames > kMaxBufferSizeOS) os_frames = kMaxBufferSizeOS;

    processInternal(os_frames);

    decimator->process(oversampled_buffer.get(), main_output.data(), num_frames);
    stereo_encoder->process(main_output.data(), num_frames);
    smooth_volume->process(main_output.data(), num_frames);
    peak_meter->process(main_output.data(), num_frames);
}

void SoundEngine::processInternal(int num_frames) {
    voice_handler.process(num_frames);

    poly_float* voice_out = voice_handler.output(0).data();
    for (int f = 0; f < num_frames; ++f) {
        oversampled_buffer[f] = voice_out[f];
    }
}

void SoundEngine::correctToTime(double time) {
    current_time = time;
}

bool SoundEngine::loadPreset(const std::string& path) {
    return preset_loader->loadFromFile(path);
}

bool SoundEngine::loadPresetFromJSON(const std::string& json_str) {
    return preset_loader->loadFromJSON(json_str);
}

bool SoundEngine::loadParameters(const std::string& path) {
    if (!param_registry.loadFromFile(path)) {
        return false;
    }
    param_registry.createControls(controls);
    return true;
}

} // namespace spectral