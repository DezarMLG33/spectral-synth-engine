#pragma once

#include "spectral/synth_voice_handler.h"
#include "spectral/wavetable.h"
#include "spectral/decimator.h"
#include "spectral/stereo_encoder.h"
#include "spectral/smooth_volume.h"
#include "spectral/peak_meter.h"
#include "spectral/parameter_registry.h"
#include "spectral/synth_constants.h"
#include <array>
#include <unordered_map>
#include <string>
#include <memory>

namespace spectral {

class PresetLoader;
class SampleSource;

class SoundEngine {
public:
    SoundEngine();
    ~SoundEngine();

    void init(float sample_rate, int max_polyphony = 32);
    void setSampleRate(float sr);
    float getSampleRate() const { return sample_rate; }
    void setOversampleAmount(int amt);
    void checkOversampling();
    void setBpm(float bpm);

    void noteOn(int note, float velocity, int channel = 0, int portamento_time = 0);
    void noteOff(int note, float velocity, int channel = 0);
    void pitchBend(int channel, float value);
    void channelPressure(int channel, float value);
    void polyPressure(int note, int channel, float value);
    void controlChange(int channel, int cc, float value);
    void mpeNoteOn(int note, float velocity, int channel, int zone);
    void mpeNoteOff(int note, int channel, int zone);
    void mpePitchBend(int channel, float value, int zone);
    void mpePressure(int channel, float value, int zone);
    void mpeSlide(int channel, float value, int zone);
    void mpeLift(int channel, float value, int zone);

    void setParameter(const std::string& name, float value);
    float getParameter(const std::string& name) const;
    void setParameters(const std::unordered_map<std::string, float>& params);

    ParameterRegistry& getParameters() { return param_registry; }
    const std::unordered_map<std::string, Value*>& getControls() { return controls; }

    Wavetable* getWavetable(int idx) { return &wavetables[idx]; }
    SampleSource* getSample() { return sample_source.get(); }
    ModulationConnectionProcessor* getModulationProcessor() { return voice_handler.getModulationProcessor(); }

    void process(int num_frames);
    void correctToTime(double time);

    Output* output(int idx) { return &main_output; }

    bool loadPreset(const std::string& path);
    bool loadPresetFromJSON(const std::string& json_str);

    // Load parameter definitions from a JSON file (for VST3 plugin where working dir differs)
    bool loadParameters(const std::string& path);

    int getActiveVoiceCount() const { return voice_handler.getActiveVoiceCount(); }
    double getCurrentTime() const { return current_time; }

    // Debug: get voice handler output directly
    Output& getVoiceHandlerOutput() { return voice_handler.output(0); }

private:
    SynthVoiceHandler voice_handler;

    std::array<Wavetable, 3> wavetables;
    std::unique_ptr<SampleSource> sample_source;

    Output main_output;
    std::unique_ptr<Decimator> decimator;
    std::unique_ptr<StereoEncoder> stereo_encoder;
    std::unique_ptr<SmoothVolume> smooth_volume;
    std::unique_ptr<PeakMeter> peak_meter;

    ParameterRegistry param_registry;
    std::unordered_map<std::string, Value*> controls;

    double current_time = 0.0;
    double sample_time = 1.0 / 44100.0;
    int oversample = 1;
    float sample_rate = 44100.0f;

    std::unique_ptr<PresetLoader> preset_loader;

    aligned_unique_ptr<poly_float[]> oversampled_buffer;

    void processInternal(int num_frames);
    void processOutputChain(int num_frames);
};

} // namespace spectral