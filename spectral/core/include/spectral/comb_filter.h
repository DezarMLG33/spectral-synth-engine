#pragma once

#include "spectral/synth_filter.h"
#include "spectral/synth_constants.h"
#include "spectral/filter_state.h"
#include "spectral/memory.h"
#include "spectral/one_pole_filter.h"
#include "spectral/futils.h"

namespace spectral {

class CombFilter : public SynthFilter {
public:
    enum FeedbackStyle {
        kComb = 0,
        kPositiveFlange = 1,
        kNegativeFlange = 2,
        kNumFeedbackStyles = 3
    };

    enum FilterStyle {
        kLowHighBlend = 0,
        kBandSpread = 1,
        kNumFilterStyles = 2
    };

    static constexpr int kNumFilterTypes = kNumFilterStyles * kNumFeedbackStyles;
    static constexpr float kBandOctaveRange = 8.0f;
    static constexpr float kBandOctaveMin = 0.0f;
    static constexpr int kMinPeriod = 2;
    static constexpr float kInputScale = 0.5f;
    static constexpr float kMaxFeedback = 1.0f;
    static constexpr float kFlangeScale = 0.70710678119f;
    static constexpr float kMinNyquistMult = 0.45351473923f;

    CombFilter(int size = 4410);  // Default ~100ms at 44.1kHz
    ~CombFilter() override = default;

    void setStyle(int s) { filter_style_ = clamp(s, 0, kNumFilterTypes - 1); }
    void setBlendTranspose(float semitones) { transpose_ = semitones; }

    void process(const poly_float* input, poly_float* output, int num_frames,
                 float midi_note, float cutoff_mod, float resonance_mod) override;
    void reset() override;

private:
    int filter_style_ = 0;

    float transpose_ = 42.0f;

    std::unique_ptr<Memory> memory_;

    FeedbackStyle feedback_style_ = kComb;
    poly_float max_period_ = poly_zero();
    poly_float feedback_ = poly_zero();
    poly_float filter_coefficient_ = poly_zero();
    poly_float filter2_coefficient_ = poly_zero();
    poly_float low_gain_ = poly_zero();
    poly_float high_gain_ = poly_zero();
    poly_float scale_ = poly_zero();

    poly_float filter_midi_cutoff_ = poly_zero();
    poly_float filter2_midi_cutoff_ = poly_zero();

    OnePoleFilterT<> feedback_filter_;
    OnePoleFilterT<> feedback_filter2_;

    FilterState filter_state_;

    static FORCE_INLINE FeedbackStyle getFeedbackStyle(int style) {
        return static_cast<FeedbackStyle>(style % kNumFeedbackStyles);
    }

    static FORCE_INLINE FilterStyle getFilterStyle(int style) {
        return static_cast<FilterStyle>(style / kNumFeedbackStyles);
    }

    static FORCE_INLINE poly_float getLowGain(poly_float blend) {
        return futils::clamp(poly_sub(poly_splat(2.0f), blend), poly_zero(), poly_splat(1.0f));
    }

    static FORCE_INLINE poly_float getHighGain(poly_float blend) {
        return futils::clamp(blend, poly_zero(), poly_splat(1.0f));
    }

    void setupFilter(const FilterState& filter_state);
    void processFilter(const poly_float* input, poly_float* output, int num_samples);

    FORCE_INLINE float getSampleRate() const { return sample_rate; }
};

} // namespace spectral