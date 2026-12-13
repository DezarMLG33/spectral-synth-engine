#pragma once

#include "spectral/poly_values.h"
#include "spectral/line_generator.h"
#include "spectral/common.h"
#include "spectral/synth_constants.h"

namespace spectral {

class RandomLfo {
public:
    enum Style { kPerlin = 0, kSampleHold = 1, kSine = 2, kLorenz = 3 };

    RandomLfo();
    ~RandomLfo() = default;

    void setStyle(Style s) { style = s; }
    void setFrequency(float sec) { frequency = sec; }
    void setSync(int s) { sync = s; }
    void setTempo(int t) { tempo = t; }
    void setStereo(float s) { stereo = clamp(s, 0.0f, 1.0f); }
    void setKeytrackTranspose(float st) { keytrack_transpose = st; }
    void setKeytrackTune(float ct) { keytrack_tune = ct; }

    void setSampleRate(float sr) { sample_rate = sr; }
    void setBpm(float bpm) { beats_per_second = bpm / 60.0f; }

    void trigger(float midi_note = 69.0f);
    float process(float midi_note = 69.0f);
    void processAudio(poly_float* output, int num_frames, float midi_note);

    void reset();

private:
    Style style = kPerlin;
    float frequency = 1.0f;
    int sync = 1;
    int tempo = 8;
    float stereo = 0.0f;
    float keytrack_transpose = -12.0f;
    float keytrack_tune = 0.0f;

    float sample_rate = 44100.0f;
    float beats_per_second = 2.0f;

    int perlin_octaves = 4;
    float perlin_persistence = 0.5f;

    float sh_value = 0.0f;
    int sh_counter = 0;

    float lorenz_x = 0.1f, lorenz_y = 0.0f, lorenz_z = 0.0f;
    float lorenz_dt = 0.01f;
    float lorenz_sigma = 10.0f, lorenz_rho = 28.0f, lorenz_beta = 8.0f/3.0f;

    float phase = 0.0f, phase_inc = 0.0f;

    void updateFrequency(float midi_note);
    float perlinNoise(float x);
    float lorenzStep();
};

} // namespace spectral