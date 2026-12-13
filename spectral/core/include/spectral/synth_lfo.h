#pragma once

#include "spectral/poly_values.h"
#include "spectral/line_generator.h"
#include "spectral/common.h"
#include "spectral/synth_constants.h"

namespace spectral {

class SynthLfo {
public:
    enum SyncType { kFree = 0, kTempo = 1, kDotted = 2, kTriplet = 3, kKeytrack = 4 };
    enum SyncOption { kSeconds = 0, kTempoSync = 1, kTempoDotted = 2, kTempoTriplet = 3, kKeytrackSync = 4 };

    SynthLfo();
    ~SynthLfo() = default;

    void setFrequency(float sec_per_cycle) { frequency = sec_per_cycle; }
    void setSync(SyncOption s) { sync = s; }
    void setTempo(int div) { tempo = div; }
    void setFadeTime(float sec) { fade_time = sec; }
    void setSmoothMode(bool on) { smooth_mode = on; }
    void setSmoothTime(float sec) { smooth_time = sec; }
    void setDelayTime(float sec) { delay_time = sec; }
    void setStereo(float s) { stereo = clamp(s, -0.5f, 0.5f); }
    void setKeytrackTranspose(float st) { keytrack_transpose = st; }
    void setKeytrackTune(float ct) { keytrack_tune = ct; }
    void setPhase(float p) { phase_offset = p; }

    void setSampleRate(float sr) { sample_rate = sr; }
    void setBpm(float bpm) { beats_per_second = bpm / 60.0f; }

    void trigger(float midi_note = 69.0f, float velocity = 1.0f);
    float process(float midi_note = 69.0f);
    void processAudio(poly_float* output, int num_frames, float midi_note);

    float getPhase() const { return phase; }
    float getFrequency() const { return current_freq; }

    void reset();

private:
    float frequency = 1.0f;
    SyncOption sync = kTempoSync;
    int tempo = 7;
    float fade_time = 0.0f;
    bool smooth_mode = true;
    float smooth_time = 0.0001f;
    float delay_time = 0.0f;
    float stereo = 0.0f;
    float keytrack_transpose = -12.0f;
    float keytrack_tune = 0.0f;
    float phase_offset = 0.0f;

    float sample_rate = 44100.0f;
    float beats_per_second = 2.0f;

    LineGenerator shape;
    float phase = 0.0f;
    float phase_inc = 0.0f;
    float current_freq = 1.0f;
    float fade_level = 0.0f;
    float fade_inc = 0.0f;
    int delay_samples = 0;
    int delay_counter = 0;

    void updateFrequency(float midi_note);
};

} // namespace spectral