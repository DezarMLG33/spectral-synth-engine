#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"
#include <vector>

namespace spectral {

class SampleSource {
public:
    SampleSource() = default;
    ~SampleSource() = default;

    void init();

    void setOn(bool v) { on = v; }
    void setLevel(float v) { level = clamp(v, 0.0f, 1.0f); }
    void setPan(float v) { pan = clamp(v, -1.0f, 1.0f); }
    void setTranspose(float v) { transpose = v; }
    void setTune(float v) { tune = v; }
    void setLoop(bool v) { loop = v; }
    void setRandomPhase(bool v) { random_phase = v; }
    void setKeytrack(bool v) { keytrack = v; }

    void loadSample(const float* data, int num_frames, int channels, float sample_rate);
    void clear();

    void process(const poly_float* pitch_mod, poly_float* output, int num_frames);

    void setSampleRate(float sr) { sample_rate = sr; }

private:
    bool on = false;
    float level = 0.707f;
    float pan = 0.0f;
    float transpose = 0.0f;
    float tune = 0.0f;
    bool loop = true;
    bool random_phase = false;
    bool keytrack = false;

    std::vector<float> sample_data_l, sample_data_r;
    int sample_frames = 0;
    int sample_channels = 1;
    float sample_sr = 44100.0f;
    float sample_rate = 44100.0f;
};

} // namespace spectral