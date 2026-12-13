#pragma once

#include "spectral/synth_filter.h"
#include "spectral/synth_constants.h"
#include "spectral/filter_state.h"
#include "spectral/one_pole_filter.h"
#include "spectral/lookup_table.h"
#include "spectral/futils.h"

namespace spectral {

class SallenKeyFilter : public SynthFilter {
public:
    static constexpr float kMinResonance = 0.0f;
    static constexpr float kMaxResonance = 2.15f;
    static constexpr float kDriveResonanceBoost = 1.1f;
    static constexpr float kMaxVisibleResonance = 2.0f;
    static constexpr float kMinCutoff = 1.0f;
    static constexpr float kMinNyquistMult = 0.45351473923f;

    enum Style {
        k12Db = 0,
        k24Db = 1,
        kNotchPassSwap = 2,
        kDualNotchBand = 3,
        kBandPeakNotch = 4,
        kShelving = 5,
        kNumStyles
    };

    SallenKeyFilter();
    ~SallenKeyFilter() override = default;

    void setStyle(int s) { style = clamp(s, 0, kNumStyles - 1); }

    void process(const poly_float* input, poly_float* output, int num_frames,
                 float midi_note, float cutoff_mod, float resonance_mod) override;
    void reset() override;

private:
    int style = 0;  // Default to k12Db

    // Filter state
    float cutoff_ = 0.0f;
    poly_float resonance_ = poly_zero();
    poly_float drive_ = poly_zero();
    poly_float post_multiply_ = poly_zero();
    poly_float low_pass_amount_ = poly_zero();
    poly_float band_pass_amount_ = poly_zero();
    poly_float high_pass_amount_ = poly_zero();

    poly_float stage1_input_ = poly_zero();

    OnePoleFilterT<> pre_stage1_;
    OnePoleFilterT<> pre_stage2_;
    OnePoleFilterT<> stage1_;
    OnePoleFilterT<> stage2_;

    // Coefficient lookup
    using CoefficientLookup = OneDimLookup<futils::computeSvfOnePoleFilterCoefficient, 2048>;
    static const CoefficientLookup coefficient_lookup_;

    FilterState filter_state_;

    // Core processing functions
    void setupFilter(const FilterState& filter_state);
    void process12(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                   poly_float current_resonance, poly_float current_drive, poly_float current_post_multiply,
                   poly_float current_low, poly_float current_band, poly_float current_high);
    void process24(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                   poly_float current_resonance, poly_float current_drive, poly_float current_post_multiply,
                   poly_float current_low, poly_float current_band, poly_float current_high);
    void processDual(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                     poly_float current_resonance, poly_float current_drive, poly_float current_post_multiply,
                     poly_float current_low, poly_float current_high);

    FORCE_INLINE void tick(poly_float audio_in, poly_float coefficient, poly_float resonance,
                           poly_float stage1_feedback_mult, poly_float drive, poly_float normalizer);
    FORCE_INLINE void tick24(poly_float audio_in, poly_float coefficient, poly_float resonance,
                             poly_float stage1_feedback_mult, poly_float drive,
                             poly_float pre_normalizer, poly_float normalizer,
                             poly_float low, poly_float band, poly_float high);

    static FORCE_INLINE poly_float tuneResonance(poly_float resonance, poly_float coefficient) {
        return resonance / futils::max(poly_splat(1.0f), poly_add(poly_mul(coefficient, poly_splat(0.09f)), poly_splat(0.97f)));
    }

    void hardReset();

    const CoefficientLookup* getCoefficientLookup() const { return &coefficient_lookup_; }
    FORCE_INLINE float getSampleRate() const { return sample_rate; }
};

} // namespace spectral