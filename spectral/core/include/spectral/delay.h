#pragma once

#include "spectral/processor.h"
#include "spectral/memory.h"
#include "spectral/one_pole_filter.h"
#include "spectral/futils.h"
#include "spectral/synth_constants.h"
#include <memory>

namespace spectral {

template<class MemoryType>
class Delay : public Processor {
public:
    static constexpr float kSpreadOctaveRange = 8.0f;
    static constexpr float kDefaultPeriod = 100.0f;
    static constexpr float kDelayHalfLife = 0.02f;
    static constexpr float kMinDampNote = 60.0f;
    static constexpr float kMaxDampNote = 136.0f;
    static constexpr float kSqrt2 = 1.41421356237f;

    enum {
        kAudio,
        kWet,
        kFrequency,
        kFrequencyAux,
        kFeedback,
        kDamping,
        kStyle,
        kFilterCutoff,
        kFilterSpread,
        kNumInputs
    };

    enum Style {
        kMono,
        kStereo,
        kPingPong,
        kMidPingPong,
        kNumStyles,
        kClampedDampened,
        kClampedUnfiltered,
        kUnclampedUnfiltered,
    };

    Delay(int size) : Processor(), sample_rate_(44100.0f) {
        memory_ = std::make_unique<MemoryType>(size);
        last_frequency_ = poly_splat(2.0f);
        feedback_ = poly_zero();
        wet_ = poly_zero();
        dry_ = poly_zero();
        filter_gain_ = poly_zero();
        low_coefficient_ = poly_zero();
        high_coefficient_ = poly_zero();
        period_ = poly_splat(std::min(kDefaultPeriod, float(size - 1)));
        hardReset();
    }

    virtual ~Delay() = default;

    void setSampleRate(float sr) override {
        Processor::setSampleRate(sr);
        sample_rate_ = sr;
    }

    void hardReset() {
        memory_->hardReset();
        filter_gain_ = poly_zero();
        low_pass_.reset();
        high_pass_.reset();
    }

    void setMaxSamples(int max_samples) {
        memory_ = std::make_unique<MemoryType>(max_samples);
        period_ = poly_splat(std::min(kDefaultPeriod, float(max_samples - 1)));
    }

    void process(int num_samples) override {
        if (!input(kAudio).source) return;
        processWithInput(input(kAudio).source->data(), num_samples);
    }

    void processWithInput(const poly_float* audio_in, int num_samples);

protected:
    Delay() : Processor() {}

    std::unique_ptr<MemoryType> memory_;
    poly_float last_frequency_;
    poly_float feedback_;
    poly_float wet_;
    poly_float dry_;
    poly_float period_;

    poly_float low_coefficient_;
    poly_float high_coefficient_;
    poly_float filter_gain_;

    OnePoleFilterT<> low_pass_;
    OnePoleFilterT<> high_pass_;

    float sample_rate_ = 44100.0f;

    static FORCE_INLINE poly_float getFilterRadius(poly_float spread) {
        return futils::max(spread * poly_splat(kSpreadOctaveRange) * poly_splat(futils::kNotesPerOctave), poly_zero());
    }

    static FORCE_INLINE poly_float saturate(poly_float value) {
        return futils::hardTanh(value);
    }

    static FORCE_INLINE poly_float saturateLarge(poly_float value) {
        static constexpr float kRatio = 8.0f;
        static constexpr float kMult = 1.0f / kRatio;
        return futils::hardTanh(value * poly_splat(kMult)) * poly_splat(kRatio);
    }

    // --- Process variants ---
    void processCleanUnfiltered(const poly_float* audio_in, int num_samples,
                                poly_float current_period, poly_float current_feedback,
                                poly_float current_wet, poly_float current_dry);

    void processUnfiltered(const poly_float* audio_in, int num_samples,
                           poly_float current_period, poly_float current_feedback,
                           poly_float current_wet, poly_float current_dry);

    void process(const poly_float* audio_in, int num_samples,
                 poly_float current_period, poly_float current_feedback,
                 poly_float current_filter_gain,
                 poly_float current_low_coefficient, poly_float current_high_coefficient,
                 poly_float current_wet, poly_float current_dry);

    void processDamped(const poly_float* audio_in, int num_samples,
                       poly_float current_period, poly_float current_feedback,
                       poly_float current_low_coefficient,
                       poly_float current_wet, poly_float current_dry);

    void processPingPong(const poly_float* audio_in, int num_samples,
                         poly_float current_period, poly_float current_feedback,
                         poly_float current_filter_gain,
                         poly_float current_low_coefficient, poly_float current_high_coefficient,
                         poly_float current_wet, poly_float current_dry);

    void processMonoPingPong(const poly_float* audio_in, int num_samples,
                             poly_float current_period, poly_float current_feedback,
                             poly_float current_filter_gain,
                             poly_float current_low_coefficient, poly_float current_high_coefficient,
                             poly_float current_wet, poly_float current_dry);

    // --- Tick functions (per-sample processing) ---
    FORCE_INLINE poly_float tickCleanUnfiltered(poly_float audio_in, poly_float period,
                                                poly_float feedback,
                                                poly_float wet, poly_float dry);

    FORCE_INLINE poly_float tickUnfiltered(poly_float audio_in, poly_float period,
                                           poly_float feedback,
                                           poly_float wet, poly_float dry);

    FORCE_INLINE poly_float tick(poly_float audio_in, poly_float period, poly_float feedback,
                                 poly_float filter_gain, poly_float low_coefficient,
                                 poly_float high_coefficient,
                                 poly_float wet, poly_float dry);

    FORCE_INLINE poly_float tickDamped(poly_float audio_in, poly_float period,
                                       poly_float feedback, poly_float low_coefficient,
                                       poly_float wet, poly_float dry);

    FORCE_INLINE poly_float tickPingPong(poly_float audio_in, poly_float period, poly_float feedback,
                                         poly_float filter_gain, poly_float low_coefficient,
                                         poly_float high_coefficient,
                                         poly_float wet, poly_float dry);

    FORCE_INLINE poly_float tickMonoPingPong(poly_float audio_in, poly_float period,
                                             poly_float feedback,
                                             poly_float filter_gain, poly_float low_coefficient,
                                             poly_float high_coefficient,
                                             poly_float wet, poly_float dry);
};

// Type aliases matching Vital
using StereoDelay = Delay<StereoMemory>;
using MultiDelay = Delay<Memory>;

} // namespace spectral