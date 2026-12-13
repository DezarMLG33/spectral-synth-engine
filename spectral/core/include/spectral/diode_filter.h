#pragma once

#include "spectral/synth_filter.h"
#include "spectral/one_pole_filter.h"

namespace spectral {

class DiodeFilter : public SynthFilter {
public:
    DiodeFilter();
    ~DiodeFilter() override = default;

    void process(const poly_float* input, poly_float* output, int num_frames,
                 float midi_note, float cutoff_mod, float resonance_mod) override;
    void reset() override;

    static constexpr float kMinResonance = 0.7f;
    static constexpr float kMaxResonance = 17.0f;

private:
    OnePoleFilter stages[4][4];
    OnePoleFilter hp[4];

    float g = 0.0f, k = 0.0f;

    void updateCoefficients(float norm_freq, float res);
};

} // namespace spectral