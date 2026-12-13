#pragma once

#include "spectral/synth_filter.h"
#include "spectral/one_pole_filter.h"

namespace spectral {

class DirtyFilter : public SynthFilter {
public:
    DirtyFilter();
    ~DirtyFilter() override = default;

    void setStyle(int s) { style = clamp(s, 0, 1); }

    void process(const poly_float* input, poly_float* output, int num_frames,
                 float midi_note, float cutoff_mod, float resonance_mod) override;
    void reset() override;

    static constexpr float kMinResonance = 0.1f;
    static constexpr float kMaxResonance = 2.15f;

private:
    int style = 1;
    OnePoleFilter stages[4][4];
    float g = 0.0f, k = 0.0f;

    void updateCoefficients(float norm_freq, float res);
};

} // namespace spectral