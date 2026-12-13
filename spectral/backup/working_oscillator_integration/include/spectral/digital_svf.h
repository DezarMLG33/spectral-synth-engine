#pragma once

#include "spectral/synth_filter.h"
#include "spectral/synth_constants.h"

namespace spectral {

class DigitalSvf : public SynthFilter {
public:
    DigitalSvf();
    ~DigitalSvf() override = default;

    void setStyle(SvfStyle s) { style = s; }
    void setGain(float db) { gain = dbToGain(clamp(db, -24.0f, 24.0f)); }

    void process(const poly_float* input, poly_float* output, int num_frames,
                 float midi_note, float cutoff_mod, float resonance_mod) override;
    void reset() override;

    static constexpr float kMinGain = -24.0f;
    static constexpr float kMaxGain = 24.0f;

private:
    SvfStyle style = SvfStyle::kLowPass;
    float gain = 1.0f;

    poly_float ic1eq[4] = {poly_zero(), poly_zero(), poly_zero(), poly_zero()};
    poly_float ic2eq[4] = {poly_zero(), poly_zero(), poly_zero(), poly_zero()};

    float f = 0.0f, q = 0.0f, damp = 0.0f;

    void updateCoefficients(float norm_freq, float res);
    poly_float getOutputLane(poly_float lp, poly_float hp, poly_float bp, poly_float x_lane,
                             poly_float gain_v, poly_float blend_v) const;
};

} // namespace spectral