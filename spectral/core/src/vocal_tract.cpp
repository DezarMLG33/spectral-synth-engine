#include "spectral/vocal_tract.h"
#include "spectral/futils.h"
#include <cmath>
#include <algorithm>

namespace spectral {

//==============================================================================
// Vowel formant tables (Hz) — Based on Fant (1960) and Peterson & Barney (1952)
// Columns: F1, F2, F3, F4, BW1, BW2, BW3, BW4, G1, G2, G3, G4
//==============================================================================
const VocalTract::VowelData VocalTract::vowel_table_[kNumVowels] = {
    // /A/ as in "father"
    { 730, 1090, 2440, 3330,  60,  60,  60,  60,  0, -5, -12, -18 },
    // /E/ as in "bed"
    { 530, 1850, 2500, 3400,  50,  50,  50,  50,  0, -8, -15, -22 },
    // /I/ as in "beat"
    { 270, 2290, 3010, 3300,  40,  40,  40,  40,  0, -6, -12, -18 },
    // /O/ as in "more"
    { 570,  840, 2410, 3450,  70,  70,  70,  70,  0, -6, -14, -20 },
    // /U/ as in "boot"
    { 300,  870, 2240, 3480,  40,  40,  40,  40,  0, -5, -10, -16 }
};

VocalTract::VocalTract(float sample_rate) : Processor(), sample_rate_(sample_rate) {
    // Default section lengths and areas (cm, cm^2) — neutral schwa-like tract
    // Section: Glottis, Pharynx, Velum, Tongue, Lip, Radiation
    section_length_[kSectionGlottis]   = 2.0f;  section_area_[kSectionGlottis]   = 1.0f;   section_loss_[kSectionGlottis]   = 0.5f;
    section_length_[kSectionPharynx]   = 5.0f;  section_area_[kSectionPharynx]   = 3.0f;   section_loss_[kSectionPharynx]   = 0.3f;
    section_length_[kSectionVelum]     = 3.0f;  section_area_[kSectionVelum]     = 0.5f;   section_loss_[kSectionVelum]     = 0.8f;
    section_length_[kSectionTongue]    = 4.0f;  section_area_[kSectionTongue]    = 1.5f;   section_loss_[kSectionTongue]    = 0.4f;
    section_length_[kSectionLip]       = 1.5f;  section_area_[kSectionLip]       = 1.0f;   section_loss_[kSectionLip]       = 0.5f;
    section_length_[kSectionRadiation] = 0.5f;  section_area_[kSectionRadiation] = 0.2f;   section_loss_[kSectionRadiation] = 1.0f;

    // Initialize formants
    for (int i = 0; i < kNumFormants; ++i) {
        formants_[i].freq = current_vowel_freqs_[i];
        formants_[i].bw = current_vowel_bws_[i];
        formants_[i].gain = futils::dbToMagnitude(current_vowel_gains_[i]);
        formants_[i].updateCoefficients(sample_rate_);
    }

    reset(poly_splat(1.0f));
}

void VocalTract::setSampleRate(float sr) {
    Processor::setSampleRate(sr);
    sample_rate_ = sr;
    for (int i = 0; i < kNumFormants; ++i) {
        formants_[i].updateCoefficients(sr);
    }
}

void VocalTract::setOversampleAmount(int /*amt*/) {
    // Oversampling handled at the engine level; formants run at process rate
}

void VocalTract::reset(poly_float /*reset_mask*/) {
    for (int i = 0; i < kNumFormants; ++i) {
        formants_[i].z1 = 0.0f;
        formants_[i].z2 = 0.0f;
    }
}

void VocalTract::setVowelMorph(Vowel from, Vowel to, float morph) {
    morph = std::clamp(morph, 0.0f, 1.0f);

    const auto& vf = vowel_table_[from];
    const auto& vt = vowel_table_[to];

    current_vowel_freqs_[0] = vf.f1 + (vt.f1 - vf.f1) * morph;
    current_vowel_freqs_[1] = vf.f2 + (vt.f2 - vf.f2) * morph;
    current_vowel_freqs_[2] = vf.f3 + (vt.f3 - vf.f3) * morph;
    current_vowel_freqs_[3] = vf.f4 + (vt.f4 - vf.f4) * morph;

    current_vowel_bws_[0]  = vf.bw1 + (vt.bw1 - vf.bw1) * morph;
    current_vowel_bws_[1]  = vf.bw2 + (vt.bw2 - vf.bw2) * morph;
    current_vowel_bws_[2]  = vf.bw3 + (vt.bw3 - vf.bw3) * morph;
    current_vowel_bws_[3]  = vf.bw4 + (vt.bw4 - vf.bw4) * morph;

    current_vowel_gains_[0] = vf.g1 + (vt.g1 - vf.g1) * morph;
    current_vowel_gains_[1] = vf.g2 + (vt.g2 - vf.g2) * morph;
    current_vowel_gains_[2] = vf.g3 + (vt.g3 - vf.g3) * morph;
    current_vowel_gains_[3] = vf.g4 + (vt.g4 - vf.g4) * morph;

    for (int i = 0; i < kNumFormants; ++i) {
        formants_[i].freq = current_vowel_freqs_[i];
        formants_[i].bw = current_vowel_bws_[i];
        formants_[i].gain = futils::dbToMagnitude(current_vowel_gains_[i]);
        formants_[i].updateCoefficients(sample_rate_);
    }
}

void VocalTract::setFormant(int formant_idx, float freq_hz, float bandwidth_hz, float gain_db) {
    if (formant_idx < 0 || formant_idx >= kNumFormants) return;
    formants_[formant_idx].freq = std::clamp(freq_hz, 50.0f, 8000.0f);
    formants_[formant_idx].bw = std::clamp(bandwidth_hz, 10.0f, 500.0f);
    formants_[formant_idx].gain = futils::dbToMagnitude(std::clamp(gain_db, -40.0f, 20.0f));
    formants_[formant_idx].updateCoefficients(sample_rate_);
}

void VocalTract::setTractLength(float cm) {
    tract_length_ = std::clamp(cm, 10.0f, 25.0f);
    // Scale all section lengths proportionally
    float scale = tract_length_ / 17.5f;
    for (int i = 0; i < kNumSections; ++i) {
        section_length_[i] *= scale;
    }
    // Shorter tract = higher formants, longer = lower
    float freq_scale = 17.5f / tract_length_;
    for (int i = 0; i < kNumFormants; ++i) {
        formants_[i].freq = current_vowel_freqs_[i] * freq_scale;
        formants_[i].updateCoefficients(sample_rate_);
    }
}

void VocalTract::setNasalCoupling(float amount) {
    nasal_coupling_ = std::clamp(amount, 0.0f, 1.0f);
    // Nasal coupling adds a zero/antiresonance — adjust bandwidths
    float nasal_bw_boost = 1.0f + nasal_coupling_ * 2.0f;
    for (int i = 0; i < kNumFormants; ++i) {
        formants_[i].bw = current_vowel_bws_[i] * nasal_bw_boost;
        formants_[i].updateCoefficients(sample_rate_);
    }
}

void VocalTract::setLipRounding(float amount) {
    lip_rounding_ = std::clamp(amount, 0.0f, 1.0f);
    // Lip rounding lowers all formant frequencies
    float round_factor = 1.0f - lip_rounding_ * 0.3f;
    for (int i = 0; i < kNumFormants; ++i) {
        formants_[i].freq = current_vowel_freqs_[i] * round_factor;
        formants_[i].updateCoefficients(sample_rate_);
    }
}

float VocalTract::getFormantFreq(int formant_idx) const {
    if (formant_idx < 0 || formant_idx >= kNumFormants) return 0.0f;
    return formants_[formant_idx].freq;
}

float VocalTract::getFormantBandwidth(int formant_idx) const {
    if (formant_idx < 0 || formant_idx >= kNumFormants) return 0.0f;
    return formants_[formant_idx].bw;
}

void VocalTract::process(int num_samples) {
    const poly_float* audio_in = input(0).source->data();
    poly_float* out[kNumFormants];
    for (int i = 0; i < kNumFormants; ++i) {
        out[i] = outputs[i].data();
    }

    for (int i = 0; i < num_samples; ++i) {
        // Extract mono from first lane (SIMD lane 0 = first voice left channel)
        alignas(16) float lane[4];
        poly_store(lane, audio_in[i]);
        float source = lane[0];

        // Run source through each formant resonator
        float f1 = formants_[0].process(source);
        float f2 = formants_[1].process(source);
        float f3 = formants_[2].process(source);
        float f4 = formants_[3].process(source);

        // Apply lip rounding / radiation filtering (simple lowpass on high formants)
        float radiation = 1.0f - lip_rounding_ * 0.3f;
        f3 *= radiation;
        f4 *= radiation * 0.7f;

        // Sum nasal coupling (adds a nasal zero / antiresonance)
        float nasal = nasal_coupling_ * 0.3f;
        f1 *= (1.0f - nasal * 0.5f);
        f2 *= (1.0f - nasal * 0.3f);

        out[0][i] = poly_splat(f1);
        out[1][i] = poly_splat(f2);
        out[2][i] = poly_splat(f3);
        out[3][i] = poly_splat(f4);
    }
}

} // namespace spectral
