#include "spectral/voice_handler.h"
#include "spectral/common.h"

namespace spectral {

void Voice::init(int id, float sample_rate) {
    voice_id = id;
    for (int i = 0; i < kNumEnvelopes; ++i) envelopes[i].setSampleRate(sample_rate);
    for (int i = 0; i < kNumLfos; ++i) lfos[i].setSampleRate(sample_rate);
    for (int i = 0; i < kNumRandomLfos; ++i) random_lfos[i].setSampleRate(sample_rate);
    for (int i = 0; i < kNumOscillators; ++i) oscillators[i].setSampleRate(sample_rate);
    pitch_smooth.setSampleRate(sample_rate);
    amplitude_smooth.setSampleRate(sample_rate);
    filter.setSampleRate(sample_rate);

    outputs.audio_out.resize(kMaxBufferSizeOS);
    for (int i = 0; i < kNumEnvelopes; ++i) outputs.env_out[i].resize(kMaxBufferSizeOS);
    for (int i = 0; i < kNumLfos; ++i) outputs.lfo_out[i].resize(kMaxBufferSizeOS);
    for (int i = 0; i < kNumRandomLfos; ++i) outputs.random_out[i].resize(kMaxBufferSizeOS);
    outputs.pitch_out.resize(kMaxBufferSizeOS);
    outputs.velocity_out.resize(kMaxBufferSizeOS);
    outputs.pitch_input.resize(kMaxBufferSizeOS);
    outputs.level_input.resize(kMaxBufferSizeOS);
    outputs.pan_input.resize(kMaxBufferSizeOS);
}

void Voice::reset() {
    active = false;
    sustain_pedal = false;
    releasing = false;
    midi_note = -1;
    velocity = 0.0f;
    mpe_pitch_bend = mpe_pressure = mpe_slide = mpe_lift = 0.0f;
    filter_on = false;
    for (int i = 0; i < kNumEnvelopes; ++i) envelopes[i].reset();
    for (int i = 0; i < kNumLfos; ++i) lfos[i].reset();
    for (int i = 0; i < kNumRandomLfos; ++i) random_lfos[i].reset();
    for (int i = 0; i < kNumOscillators; ++i) oscillators[i].setOn(false);
    filter.hardReset();
}

void Voice::setSampleRate(float sr) {
    for (int i = 0; i < kNumEnvelopes; ++i) envelopes[i].setSampleRate(sr);
    for (int i = 0; i < kNumLfos; ++i) lfos[i].setSampleRate(sr);
    for (int i = 0; i < kNumRandomLfos; ++i) random_lfos[i].setSampleRate(sr);
    for (int i = 0; i < kNumOscillators; ++i) oscillators[i].setSampleRate(sr);
    pitch_smooth.setSampleRate(sr);
    amplitude_smooth.setSampleRate(sr);
    filter.setSampleRate(sr);
}

void Voice::setBpm(float bpm) {
    for (int i = 0; i < kNumLfos; ++i) lfos[i].setBpm(bpm);
    for (int i = 0; i < kNumRandomLfos; ++i) random_lfos[i].setBpm(bpm);
}

} // namespace spectral