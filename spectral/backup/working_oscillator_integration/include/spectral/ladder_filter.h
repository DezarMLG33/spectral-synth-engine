#pragma once

#include "spectral/synth_filter.h"
#include "spectral/synth_constants.h"
#include "spectral/one_pole_filter.h"

namespace spectral {

class LadderFilter : public SynthFilter {
public:
    LadderFilter();
    ~LadderFilter() override = default;

    void setStyle(LadderStyle s) { style = s; }

    void process(const poly_float* input, poly_float* output, int num_frames,
                 float midi_note, float cutoff_mod, float resonance_mod) override;
    void reset() override;

    static constexpr int kNumStages = 4;
    static constexpr float kResonanceTuning = 1.66f;

private:
    LadderStyle style = LadderStyle::k24dB;

    OnePoleFilter stages[kNumStages][4];

    float g = 0.0f, k = 0.0f;

    void updateCoefficients(float norm_freq, float res);
};

} // namespace spectral