#pragma once

#include "spectral/processor.h"
#include "spectral/poly_values.h"
#include "spectral/common.h"
#include <array>
#include <vector>
#include <algorithm>

namespace spectral {

//==============================================================================
// Vocal Tract — Physical modelling of the human vocal tract
//
// Implements a cascade of resonant tubes (formants) based on the classic
// source-filter model. The tract is modelled as a series of lossless acoustic
// tubes of varying cross-sectional area, which produce formant resonances at
// frequencies determined by the tube lengths and areas.
//
// Reference: Fant, G. (1960). "Acoustic Theory of Speech Production".
//==============================================================================

class VocalTract : public Processor {
public:
    static constexpr int kNumSections = 6;   // Number of tube sections
    static constexpr int kNumFormantsOut = 4; // Formant output taps

    enum Section {
        kSectionGlottis = 0,   // Glottis (source)
        kSectionPharynx = 1,   // Pharynx
        kSectionVelum   = 2,   // Velum / nasal coupling
        kSectionTongue  = 3,   // Tongue body
        kSectionLip     = 4,   // Lip opening
        kSectionRadiation = 5  // Radiation at lips
    };

    enum FormantTap {
        kF1 = 0, kF2, kF3, kF4,
        kNumFormants
    };

    VocalTract(float sample_rate = 44100.0f);
    ~VocalTract() override = default;

    void setSampleRate(float sr) override;
    void setOversampleAmount(int amt) override;

    void process(int num_samples) override;
    void reset(poly_float reset_mask);

    int numInputs() const override { return 1; }
    int numOutputs() const override { return kNumFormantsOut; }
    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

    // Vowel targets (Fant-style formant frequencies in Hz)
    enum Vowel {
        kVowelA,   // father
        kVowelE,   // bed
        kVowelI,   // beat
        kVowelO,   // more
        kVowelU,   // boot
        kNumVowels
    };

    // Morph between two vowels (0.0 = from, 1.0 = to)
    void setVowelMorph(Vowel from, Vowel to, float morph);

    // Direct formant control (Hz)
    void setFormant(int formant_idx, float freq_hz, float bandwidth_hz, float gain_db);

    // Global tract parameters
    void setTractLength(float cm);        // Overall length in cm
    void setNasalCoupling(float amount);  // 0 = none, 1 = full nasal
    void setLipRounding(float amount);    // 0 = spread, 1 = rounded

    // Get current formant frequencies (for display/metering)
    float getFormantFreq(int formant_idx) const;
    float getFormantBandwidth(int formant_idx) const;

private:
    float sample_rate_ = 44100.0f;

    // Tube section parameters
    float section_length_[kNumSections];    // cm
    float section_area_[kNumSections];      // cm^2
    float section_loss_[kNumSections];      // wall loss per section

    // Formant resonator state (one biquad per formant)
    struct FormantResonator {
        float freq = 500.0f;
        float bw = 50.0f;
        float gain = 1.0f;
        float z1 = 0.0f, z2 = 0.0f;
        float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f, a0 = 1.0f;
        void updateCoefficients(float sr);
        float process(float x);
    } formants_[kNumFormants];

    // Vowel formant tables (F1, F2, F3, F4 in Hz; bandwidths; gains)
    struct VowelData {
        float f1, f2, f3, f4;
        float bw1, bw2, bw3, bw4;
        float g1, g2, g3, g4;
    };
    static const VowelData vowel_table_[kNumVowels];

    float current_vowel_freqs_[kNumFormants] = {500, 1500, 2500, 3500};
    float current_vowel_bws_[kNumFormants] = {50, 50, 50, 50};
    float current_vowel_gains_[kNumFormants] = {0, 0, 0, 0};

    float tract_length_ = 17.5f;   // cm (average adult male)
    float nasal_coupling_ = 0.0f;
    float lip_rounding_ = 0.0f;

    Input inputs[1];
    Output outputs[kNumFormantsOut];
};

// Inline coefficient update for resonators
inline void VocalTract::FormantResonator::updateCoefficients(float sr) {
    // Second-order bandpass resonator (RBJ biquad)
    float w0 = 2.0f * 3.14159265358979323846f * freq / sr;
    float alpha = std::sin(w0) * std::sinh(std::log(2.0f) / 2.0f * bw * w0 / std::sin(w0));

    float cos_w0 = std::cos(w0);

    b0 = alpha;
    b1 = 0.0f;
    b2 = -alpha;
    a0 = 1.0f + alpha;
    a1 = -2.0f * cos_w0;
    a2 = 1.0f - alpha;

    // Normalize
    float inv_a0 = 1.0f / a0;
    b0 *= inv_a0; b1 *= inv_a0; b2 *= inv_a0;
    a1 *= inv_a0; a2 *= inv_a0;
}

inline float VocalTract::FormantResonator::process(float x) {
    float y = b0 * x + b1 * z1 + b2 * z2 - a1 * z1 - a2 * z2;
    z2 = z1;
    z1 = y;
    return y * gain;
}

} // namespace spectral
