#pragma once

#include "spectral/synth_filter.h"

namespace spectral {

class PhaserFilter : public SynthFilter {
public:
    PhaserFilter();
    ~PhaserFilter() override = default;

    void process(const poly_float* input, poly_float* output, int num_frames,
                 float midi_note, float cutoff_mod, float resonance_mod) override;
    void reset() override;

    static constexpr float kMinResonance = 0.0f;
    static constexpr float kMaxResonance = 1.0f;
    static constexpr float kMinCutoff = 1.0f;

private:
    struct APStage {
        float z[4];
        float coeff = 0.0f;
    } stages[4][4];

    float center_freq = 440.0f;
    float lfo_phase = 0.0f;
    float lfo_depth = 24.0f;
    float feedback = 0.0f;
    float spread = 0.3333f;

    void updateCoefficients(float midi_note, float cutoff_mod);
};

} // namespace spectral