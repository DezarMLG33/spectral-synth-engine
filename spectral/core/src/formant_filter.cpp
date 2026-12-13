#include "spectral/formant_filter.h"
#include "spectral/futils.h"
#include "spectral/poly_values.h"
#include <cmath>

namespace spectral {

FormantFilter::FormantFilter() {
    initFormantTables();
}

FormantFilter::~FormantFilter() {
    delete formant_manager_;
}

void FormantFilter::initFormantTables() {
    // Formant values for vowels A, O, I, E, U
    // Based on Vital's formant_filter.cpp
    static const FormantValues formant_a[kNumFormants] = {
        {-2.0f, 0.66f, 75.7552343327f},
        {-8.0f, 0.75f, 84.5454706023f},
        {-9.0f, 1.0f, 100.08500317f},
        {-10.0f, 1.0f, 101.645729657f}
    };

    static const FormantValues formant_e[kNumFormants] = {
        {0.0f, 0.66f, 67.349957715f},
        {-14.0f, 0.75f, 92.39951181f},
        {-4.0f, 1.0f, 99.7552343327f},
        {-14.0f, 1.0f, 103.349957715f}
    };

    static const FormantValues formant_i[kNumFormants] = {
        {0.0f, 0.8f, 61.7825925179f},
        {-15.0f, 0.75f, 94.049554095f},
        {-17.0f, 1.0f, 101.03821678f},
        {-20.0f, 1.0f, 103.618371471f}
    };

    static const FormantValues formant_o[kNumFormants] = {
        {-2.0f, 0.7f, 67.349957715f},
        {-6.0f, 0.75f, 79.349957715f},
        {-14.0f, 1.0f, 99.7552343327f},
        {-14.0f, 1.0f, 101.03821678f}
    };

    static const FormantValues formant_u[kNumFormants] = {
        {0.0f, 0.7f, 65.0382167797f},
        {-20.0f, 0.75f, 74.3695077237f},
        {-17.0f, 1.0f, 100.408607741f},
        {-14.0f, 1.0f, 101.645729657f}
    };

    // Style 1: AOIE (A-O-I-E)
    static const FormantValues* formant_style1[kNumFormantPositions] = {
        formant_a, formant_o, formant_i, formant_e
    };

    // Style 2: AIUO (A-I-U-O)
    static const FormantValues* formant_style2[kNumFormantPositions] = {
        formant_a, formant_i, formant_u, formant_o
    };

    static const FormantValues* const* formant_styles[kNumFormantStyles] = {
        formant_style2,  // kAIUO
        formant_style1   // kAOIE
    };

    for (int s = 0; s < kNumFormantStyles; ++s) {
        for (int p = 0; p < kNumFormantPositions; ++p) {
            for (int f = 0; f < kNumFormants; ++f) {
                formant_tables_[s][p][f] = formant_styles[s][p][f];
            }
        }
    }
    tables_initialized_ = true;
}

FormantFilter::FormantValues FormantFilter::interpolateFormants(float x, float y, int formant_idx) const {
    const FormantValues& tl = formant_tables_[style][0][formant_idx];  // Top-Left
    const FormantValues& tr = formant_tables_[style][1][formant_idx];  // Top-Right
    const FormantValues& bl = formant_tables_[style][2][formant_idx];  // Bottom-Left
    const FormantValues& br = formant_tables_[style][3][formant_idx];  // Bottom-Right

    // Bilinear interpolation
    float gain = (1-x)*(1-y)*tl.gain + x*(1-y)*tr.gain + (1-x)*y*bl.gain + x*y*br.gain;
    float resonance = (1-x)*(1-y)*tl.resonance + x*(1-y)*tr.resonance + (1-x)*y*bl.resonance + x*y*br.resonance;
    float midi_cutoff = (1-x)*(1-y)*tl.midi_cutoff + x*(1-y)*tr.midi_cutoff + (1-x)*y*bl.midi_cutoff + x*y*br.midi_cutoff;

    return {gain, resonance, midi_cutoff};
}

void FormantFilter::updateFormants(float midi_note, float cutoff_mod, float resonance_mod, float pass_blend) {
    if (!formant_manager_) {
        formant_manager_ = new FormantManager(kNumFormants);
        formant_manager_->init(sample_rate);
    }

    for (int i = 0; i < kNumFormants; ++i) {
        FormantValues fv = interpolateFormants(formant_x, formant_y, i);

        FilterState fs;
        fs.midi_cutoff = poly_splat(fv.midi_cutoff);
        // Interpolate with center midi based on pass_blend
        fs.midi_cutoff = poly_add(
            poly_mul(poly_splat(1.0f - pass_blend), fs.midi_cutoff),
            poly_mul(poly_splat(pass_blend), poly_splat(kCenterMidi))
        );
        // Add transpose
        fs.midi_cutoff = poly_add(fs.midi_cutoff, poly_splat(formant_transpose));
        // Add cutoff_mod
        fs.midi_cutoff = poly_add(fs.midi_cutoff, poly_splat(cutoff_mod));

        fs.resonance_percent = poly_splat(fv.resonance * formant_resonance * resonance_mod);
        fs.gain = poly_splat(fv.gain);
        fs.style = FilterState::k12Db;
        fs.pass_blend = poly_splat(1.0f);

        DigitalSvf* formant = formant_manager_->getFormant(i);
        formant->setupFilter(fs);
    }
}

void FormantFilter::process(const poly_float* input, poly_float* output, int num_frames,
                            float midi_note, float cutoff_mod, float resonance_mod) {
    updateFormants(midi_note, cutoff_mod, resonance_mod, 0.0f);

    // Use formant manager to process
    formant_manager_->process(input, output, num_frames);

    // Apply blend
    poly_float blend_v = poly_splat(blend);
    poly_float one_minus_blend = poly_splat(1.0f - blend);

    if (blend <= 1.0f) {
        for (int f = 0; f < num_frames; ++f) {
            output[f] = poly_add(poly_mul(one_minus_blend, input[f]), poly_mul(blend_v, output[f]));
        }
    } else {
        float t = blend - 1.0f;
        poly_float t_v = poly_splat(t);
        poly_float one_minus_t = poly_splat(1.0f - t);
        for (int f = 0; f < num_frames; ++f) {
            poly_float inv = poly_mul(poly_splat(-1.0f), output[f]);
            output[f] = poly_add(poly_mul(one_minus_t, output[f]), poly_mul(t_v, inv));
        }
    }
}

void FormantFilter::reset() {
    if (formant_manager_) {
        formant_manager_->reset();
    }
}

} // namespace spectral