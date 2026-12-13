#pragma once

#include "spectral/voice_handler.h"
#include "spectral/processor.h"
#include "spectral/synth_constants.h"
#include "spectral/modulation_connection_processor.h"
#include "spectral/value.h"
#include <array>
#include <atomic>
#include <mutex>

namespace spectral {

class SynthVoiceHandler : public Processor {
public:
    SynthVoiceHandler();
    ~SynthVoiceHandler() override;

    void setSampleRate(float sr) override;
    void setOversampleAmount(int amt) override;
    void setBpm(float bpm);

    ModulationConnectionProcessor* getModulationProcessor() { return mod_processor.get(); }

    Output* getModSource(const std::string& name);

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

    Voice* allocateVoice(int note, float velocity, int channel);
    void releaseVoice(Voice* voice);
    void stealVoice(VoicePriority priority);

    void setParameter(const std::string& name, float value);
    float getParameter(const std::string& name) const;

    int numInputs() const override { return 0; }
    int numOutputs() const override { return 1; }
    Input& input(int) override { static Input dummy; return dummy; }
    Output& output(int idx) override { return main_output; }

    void process(int num_frames) override;

    int getActiveVoiceCount() const;
    int getVoiceIndex(int note, int channel) const;

private:
    std::array<Voice, kMaxPolyphony - 1> voices;
    std::atomic<int> next_voice_id{0};

    VoicePriority voice_priority = VoicePriority::kRoundRobin;
    VoiceOverride voice_override = VoiceOverride::kKill;
    int polyphony = 8;

    struct MPEZone {
        int master_channel = 0;
        int member_channels[16] = {0};
        int next_channel = 1;
    } mpe_zone;

    std::unique_ptr<ModulationConnectionProcessor> mod_processor;

    struct ModSource {
        std::string name;
        Output* output = nullptr;
    };
    std::vector<ModSource> mod_sources;

    Output main_output;

    Value volume_control;
    Value pitch_bend_range_control;
    Value portamento_time_control;
    Value portamento_slope_control;

    double current_time = 0.0;
    double sample_time = 1.0 / 44100.0;
    int frames_processed = 0;

    float last_pitch = 0.0f;
    float target_pitch = 0.0f;
    float portamento_rate = 0.0f;

    float sample_rate = 44100.0f;
    int oversample = 1;

    Wavetable* wavetables = nullptr;

    Voice* findVoice(int note, int channel);
    void updateVoicePitch(Voice* voice, float pitch);
    void updateModulationSources();
    void processVoices(int num_frames);
    
public:
    void setWavetables(std::array<Wavetable, 3>& wt) { wavetables = wt.data(); }
};

} // namespace spectral