#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"
#include "spectral/processor.h"
#include "spectral/synth_constants.h"
#include "spectral/envelope.h"
#include "spectral/synth_lfo.h"
#include "spectral/random_lfo.h"
#include "spectral/synth_oscillator.h"
#include "spectral/digital_svf.h"
#include "spectral/value.h"
#include <array>
#include <atomic>

namespace spectral {

class Voice {
public:
    Voice() = default;
    ~Voice() {
        outputs.audio_out.free();
        for (int i = 0; i < kNumEnvelopes; ++i) outputs.env_out[i].free();
        for (int i = 0; i < kNumLfos; ++i) outputs.lfo_out[i].free();
        for (int i = 0; i < kNumRandomLfos; ++i) outputs.random_out[i].free();
        outputs.pitch_out.free();
        outputs.velocity_out.free();
    }

    int voice_id = -1;
    int age = 0;
    int midi_note = -1;
    int midi_channel = 0;
    float velocity = 0.0f;

    float mpe_pitch_bend = 0.0f;
    float mpe_pressure = 0.0f;
    float mpe_slide = 0.0f;
    float mpe_lift = 0.0f;

    double start_time = 0.0;
    double note_on_time = 0.0;
    double note_off_time = -1.0;

    std::atomic<bool> active{false};
    std::atomic<bool> sustain_pedal{false};
    std::atomic<bool> sustained{false};
    std::atomic<bool> releasing{false};

    Envelope envelopes[kNumEnvelopes];
    SynthLfo lfos[kNumLfos];
    RandomLfo random_lfos[kNumRandomLfos];
    SynthOscillator oscillators[kNumOscillators];
    DigitalSvf filter;

    SmoothValue pitch_smooth;
    SmoothValue amplitude_smooth;

    bool filter_on = false;

    struct VoiceOutputs {
        Output audio_out;
        Output env_out[kNumEnvelopes];
        Output lfo_out[kNumLfos];
        Output random_out[kNumRandomLfos];
        Output pitch_out;
        Output velocity_out;
        Output pitch_input;
        Output level_input;
        Output pan_input;
    } outputs;

    void init(int id, float sample_rate);
    void reset();
    void setSampleRate(float sr);
    void setBpm(float bpm);
};

} // namespace spectral