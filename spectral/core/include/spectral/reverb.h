#pragma once

#include "spectral/processor.h"
#include "spectral/one_pole_filter.h"
#include "spectral/memory.h"
#include "spectral/futils.h"
#include "spectral/poly_values.h"
#include "spectral/matrix.h"
#include "spectral/lookup_table.h"
#include "spectral/synth_constants.h"

namespace spectral {

class Reverb : public Processor {
public:
    static constexpr mono_float kT60Amplitude = 0.001f;
    static constexpr mono_float kAllpassFeedback = 0.6f;
    static constexpr float kMinDelay = 3.0f;

    static constexpr int kBaseSampleRate = 44100;
    static constexpr int kDefaultSampleRate = 88200;
    static constexpr int kNetworkSize = 16;
    static constexpr int kBaseFeedbackBits = 14;
    static constexpr int kExtraLookupSample = 4;
    static constexpr int kBaseAllpassBits = 10;
    static constexpr int kNetworkContainers = kNetworkSize / kPolySize;
    static constexpr int kMinSizePower = -3;
    static constexpr int kMaxSizePower = 1;
    static constexpr float kSizePowerRange = kMaxSizePower - kMinSizePower;

    static const poly_int kAllpassDelays[kNetworkContainers];
    static const poly_float kFeedbackDelays[kNetworkContainers];

    enum {
        kAudio,
        kDecayTime,
        kPreLowCutoff,
        kPreHighCutoff,
        kLowCutoff,
        kLowGain,
        kHighCutoff,
        kHighGain,
        kChorusAmount,
        kChorusFrequency,
        kStereoWidth,
        kSize,
        kDelay,
        kWet,
        kNumInputs
    };

    Reverb();
    virtual ~Reverb() = default;

    void process(int num_samples) override;
    void processWithInput(const poly_float* audio_in, int num_samples);

    void setSampleRate(float sr) override;
    FORCE_INLINE int getSampleRate() const { return sample_rate_; }
    void hardReset();

    int numInputs() const override { return kNumInputs; }
    int numOutputs() const override { return 1; }
    Input& input(int index) override { return inputs[index]; }
    Output& output(int index) override { return outputs[index]; }

private:
    Input inputs[kNumInputs];
    Output outputs[1];

private:
    // Memory and delay buffers
    std::unique_ptr<StereoMemory> memory_;

    std::unique_ptr<poly_float[]> allpass_lookups_[kNetworkContainers];
    std::unique_ptr<mono_float[]> feedback_memories_[kNetworkSize];
    mono_float* feedback_lookups_[kNetworkSize];
    poly_float decays_[kNetworkContainers];

    // Shelf filters for feedback network
    OnePoleFilterT<> low_shelf_filters_[kNetworkContainers];
    OnePoleFilterT<> high_shelf_filters_[kNetworkContainers];

    // Pre-filters
    OnePoleFilterT<> low_pre_filter_;
    OnePoleFilterT<> high_pre_filter_;

    // Filter coefficients
    poly_float low_pre_coefficient_;
    poly_float high_pre_coefficient_;
    poly_float low_coefficient_;
    poly_float low_amplitude_;
    poly_float high_coefficient_;
    poly_float high_amplitude_;

    // Chorus modulation
    mono_float chorus_phase_;
    poly_float chorus_amount_;
    poly_float feedback_;
    poly_float damping_;
    poly_float sample_delay_;
    poly_float sample_delay_increment_;
    poly_float dry_;
    poly_float wet_;
    int write_index_;

    // Buffer sizing
    int max_allpass_size_;
    int max_feedback_size_;
    int feedback_mask_;
    int allpass_mask_;
    int poly_allpass_mask_;
    
    // Sample rate
    int sample_rate_;

    // Helper functions
    FORCE_INLINE float getSampleRateRatio(int sample_rate) { return sample_rate / (1.0f * kBaseSampleRate); }
    FORCE_INLINE int getBufferScale(int sample_rate) {
        int scale = 1;
        float ratio = getSampleRateRatio(sample_rate);
        for (; scale < ratio; scale *= 2)
            ;
        return scale;
    }
    void setupBuffersForSampleRate(int sample_rate);

    FORCE_INLINE poly_float readFeedback(const mono_float* const* lookups, poly_float offset) {
        poly_float write_offset = poly_sub(poly_splat(static_cast<float>(write_index_)), offset);
        poly_float floored_offset = poly_floor(write_offset);
        poly_float t = poly_sub(write_offset, floored_offset);
        matrix interpolation_matrix = getPolynomialInterpolationMatrix(t);
        poly_int indices = poly_int_and(poly_to_int(floored_offset), poly_int_splat(feedback_mask_));
        matrix value_matrix = getValueMatrix(lookups, indices);
        value_matrix.transpose();
        return interpolation_matrix.multiplyAndSumRows(value_matrix);
    }

    FORCE_INLINE poly_float readAllpass(const mono_float* lookup, poly_int offset) {
        poly_int write_index_poly = poly_int_splat(write_index_ * kPolySize);
        poly_int indices = poly_int_and(_mm_sub_epi32(write_index_poly, offset), poly_int_splat(allpass_mask_));
        alignas(16) int32_t idx[4];
        poly_int_store(idx, indices);
        return poly_make(lookup[idx[3]], lookup[idx[2]], lookup[idx[1]], lookup[idx[0]]);
    }

    FORCE_INLINE void wrapFeedbackBuffer(mono_float* buffer) {
        buffer[0] = buffer[max_feedback_size_];
        buffer[max_feedback_size_ + 1] = buffer[1];
        buffer[max_feedback_size_ + 2] = buffer[2];
        buffer[max_feedback_size_ + 3] = buffer[3];
    }
};

} // namespace spectral