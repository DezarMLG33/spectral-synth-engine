#pragma once

#include "spectral/synth_filter.h"
#include "spectral/memory.h"
#include "spectral/one_pole_filter.h"

namespace spectral {

class CombFilter : public SynthFilter {
public:
    CombFilter();
    ~CombFilter() override = default;

    void setStyle(CombStyle s) { style = s; }
    void setBlendTranspose(float semitones) { blend_transpose = semitones; }
    void setFormantX(float x) { formant_x = clamp(x, 0.0f, 1.0f); }
    void setFormantY(float y) { formant_y = clamp(y, 0.0f, 1.0f); }

    void process(const poly_float* input, poly_float* output, int num_frames,
                 float midi_note, float cutoff_mod, float resonance_mod) override;
    void reset() override;

    static constexpr float kMinResonance = 0.0f;
    static constexpr float kMaxResonance = 1.0f;
    static constexpr float kMinCutoff = 1.0f;

private:
    CombStyle style = CombStyle::kComb;
    float blend_transpose = 42.0f;
    float formant_x = 0.5f, formant_y = 0.5f;

    StereoMemory delay_mem[4];
    OnePoleFilter fb_filter[4];

    float delay_time = 0.0f;
    float feedback = 0.0f;

    void updateDelay(float midi_note);
};

} // namespace spectral