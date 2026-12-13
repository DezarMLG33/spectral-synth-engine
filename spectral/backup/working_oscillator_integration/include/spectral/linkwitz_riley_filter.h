#pragma once

#include "spectral/synth_filter.h"
#include "spectral/common.h"

namespace spectral {

class LinkwitzRileyFilter : public SynthFilter {
public:
    LinkwitzRileyFilter();
    ~LinkwitzRileyFilter() override = default;

    void setStyle(int order) { lr_order = clamp(order, 2, 4); lr_order &= ~1; } // even orders only
    void setCrossoverFreq(float freq) { crossover_freq = clamp(freq, 20.0f, 20000.0f); }

    void process(const poly_float* input, poly_float* output, int num_frames,
                 float midi_note, float cutoff_mod, float resonance_mod) override;
    void reset() override;

    void getOutputs(poly_float* low_out, poly_float* high_out, int num_frames);

private:
    int lr_order = 4; // 2 or 4 (12dB or 24dB per octave)
    float crossover_freq = 1000.0f;

    struct BiquadStage {
        poly_float a[3], b[3];
        poly_float z[3];
    } low_stages[2], high_stages[2];

    void updateCoefficients(float freq);
};

} // namespace spectral