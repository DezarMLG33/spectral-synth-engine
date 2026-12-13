#pragma once

#include "spectral/synth_filter.h"
#include "spectral/synth_constants.h"
#include "spectral/formant_manager.h"

namespace spectral {

class FormantFilter : public SynthFilter {
public:
    FormantFilter();
    ~FormantFilter() override;

    enum FormantStyle {
        kAOIE,
        kAIUO,
        kNumFormantStyles
    };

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

    FormantManager* formant_manager_ = nullptr;

    struct FormantValues {
        float gain;
        float resonance;
        float midi_cutoff;
    };

    void initFormantTables();
    FormantValues interpolateFormants(float formant_x, float formant_y, int formant_idx) const;
    void updateFormants(float midi_note, float cutoff_mod, float resonance_mod, float pass_blend);

    static constexpr float kCenterMidi = 80.0f;
    static constexpr int kNumFormantPositions = 4;

    FormantValues formant_tables_[kNumFormantStyles][kNumFormantPositions][kNumFormants];
    bool tables_initialized_ = false;
};

} // namespace spectral