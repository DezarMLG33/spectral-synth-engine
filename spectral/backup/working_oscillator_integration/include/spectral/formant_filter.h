#pragma once

#include "spectral/synth_filter.h"
#include "spectral/synth_constants.h"

namespace spectral {

class FormantFilter : public SynthFilter {
public:
    FormantFilter();
    ~FormantFilter() override = default;

    void setStyle(FormantStyle s) { style = s; }
    void setFormantTranspose(float st) { formant_transpose = clamp(st, -12.0f, 12.0f); }
    void setFormantResonance(float r) { formant_resonance = clamp(r, 0.3f, 1.0f); }
    void setFormantSpread(float s) { formant_spread = clamp(s, -1.0f, 1.0f); }
    void setFormantXY(float x, float y) {
        formant_x = clamp(x, 0.0f, 1.0f);
        formant_y = clamp(y, 0.0f, 1.0f);
    }

    void process(const poly_float* input, poly_float* output, int num_frames,
                 float midi_note, float cutoff_mod, float resonance_mod) override;
    void reset() override;

private:
    FormantStyle style = FormantStyle::kAOIE;
    float formant_transpose = 0.0f;
    float formant_resonance = 0.85f;
    float formant_spread = 0.0f;
    float formant_x = 0.5f, formant_y = 0.5f;

    void updateFormants(float midi_note);
};

} // namespace spectral