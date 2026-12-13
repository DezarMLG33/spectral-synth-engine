#pragma once

#include "spectral/processor.h"
#include "spectral/futils.h"
#include "spectral/poly_values.h"
#include "spectral/linkwitz_riley_filter.h"

namespace spectral {

class Compressor : public Processor {
public:
    static constexpr float kRmsTime = 0.025f;
    static constexpr float kMaxExpandMult = 32.0f;
    static constexpr float kMinGain = -30.0f;
    static constexpr float kMaxGain = 30.0f;
    static constexpr float kMinThreshold = -100.0f;
    static constexpr float kMaxThreshold = 12.0f;
    static constexpr float kMinSampleEnvelope = 5.0f;
    static constexpr float kMsPerSec = 1000.0f;

    enum {
        kAudio,
        kUpperThreshold,
        kLowerThreshold,
        kUpperRatio,
        kLowerRatio,
        kOutputGain,
        kAttack,
        kRelease,
        kMix,
        kNumInputs
    };

    enum {
        kAudioOut,
        kNumOutputs
    };

    Compressor(float base_attack_ms_first, float base_release_ms_first,
               float base_attack_ms_second, float base_release_ms_second);
    ~Compressor() override = default;

    void setSampleRate(float sr) override {
        Processor::setSampleRate(sr);
        sample_rate_ = sr;
    }

    void setOversampleAmount(int amt) override {
        Processor::setOversampleAmount(amt);
    }

    void process(int num_samples) override;

    int numInputs() const override { return kNumInputs; }
    int numOutputs() const override { return kNumOutputs; }
    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

    void reset() { 
        input_mean_squared_ = poly_zero();
        output_mean_squared_ = poly_zero();
        output_mult_ = poly_zero();
        mix_ = poly_zero();
        high_enveloped_mean_squared_ = poly_zero();
        low_enveloped_mean_squared_ = poly_zero();
    }

    FORCE_INLINE poly_float getInputMeanSquared() const { return input_mean_squared_; }
    FORCE_INLINE poly_float getOutputMeanSquared() const { return output_mean_squared_; }

private:
    poly_float computeMeanSquared(const poly_float* audio_in, int num_samples, poly_float mean_squared);
    void processRms(const poly_float* audio_in, int num_samples);
    void scaleOutput(const poly_float* audio_input, int num_samples);

    poly_float input_mean_squared_ = poly_zero();
    poly_float output_mean_squared_ = poly_zero();
    poly_float high_enveloped_mean_squared_ = poly_zero();
    poly_float low_enveloped_mean_squared_ = poly_zero();

    poly_float mix_ = poly_zero();

    poly_float base_attack_ms_ = poly_zero();
    poly_float base_release_ms_ = poly_zero();

    poly_float output_mult_ = poly_zero();
    float sample_rate_ = 44100.0f;

    Input inputs[kNumInputs];
    Output outputs[kNumOutputs];
};

class MultibandCompressor : public Processor {
public:
    enum BandOptions {
        kMultiband,
        kLowBand,
        kHighBand,
        kSingleBand,
        kNumBandOptions
    };

    enum {
        kAudio,
        kLowUpperRatio,
        kBandUpperRatio,
        kHighUpperRatio,
        kLowLowerRatio,
        kBandLowerRatio,
        kHighLowerRatio,
        kLowUpperThreshold,
        kBandUpperThreshold,
        kHighUpperThreshold,
        kLowLowerThreshold,
        kBandLowerThreshold,
        kHighLowerThreshold,
        kLowOutputGain,
        kBandOutputGain,
        kHighOutputGain,
        kAttack,
        kRelease,
        kEnabledBands,
        kMix,
        kNumInputs
    };

    enum {
        kAudioOut,
        kLowInputMeanSquared,
        kBandInputMeanSquared,
        kHighInputMeanSquared,
        kLowOutputMeanSquared,
        kBandOutputMeanSquared,
        kHighOutputMeanSquared,
        kNumOutputs
    };

    static constexpr float kLowAttackMs = 2.8f;
    static constexpr float kBandAttackMs = 1.4f;
    static constexpr float kHighAttackMs = 0.7f;
    static constexpr float kLowReleaseMs = 40.0f;
    static constexpr float kBandReleaseMs = 28.0f;
    static constexpr float kHighReleaseMs = 15.0f;

    MultibandCompressor();
    ~MultibandCompressor() override = default;

    void setSampleRate(float sr) override {
        Processor::setSampleRate(sr);
        sample_rate_ = sr;
        low_band_filter_.setSampleRate(sr);
        band_high_filter_.setSampleRate(sr);
        low_band_compressor_.setSampleRate(sr);
        band_high_compressor_.setSampleRate(sr);
    }

    void setOversampleAmount(int amt) override {
        Processor::setOversampleAmount(amt);
        low_band_filter_.setOversampleAmount(amt);
        band_high_filter_.setOversampleAmount(amt);
        low_band_compressor_.setOversampleAmount(amt);
        band_high_compressor_.setOversampleAmount(amt);
    }

    void process(int num_samples) override;

    int numInputs() const override { return kNumInputs; }
    int numOutputs() const override { return kNumOutputs; }
    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

    void reset() {
        low_band_filter_.reset(poly_splat(1.0f));
        band_high_filter_.reset(poly_splat(1.0f));
        low_band_compressor_.reset();
        band_high_compressor_.reset();
        
        output(kLowInputMeanSquared).data()[0] = poly_zero();
        output(kLowOutputMeanSquared).data()[0] = poly_zero();
        output(kBandInputMeanSquared).data()[0] = poly_zero();
        output(kBandOutputMeanSquared).data()[0] = poly_zero();
        output(kHighInputMeanSquared).data()[0] = poly_zero();
        output(kHighOutputMeanSquared).data()[0] = poly_zero();
        
        was_low_enabled_ = false;
        was_high_enabled_ = false;
    }

private:
    void packFilterOutput(LinkwitzRileyFilter* filter, int num_samples, poly_float* dest);
    void packLowBandCompressor(int num_samples, poly_float* dest);
    void writeAllCompressorOutputs(int num_samples, poly_float* dest);
    void writeCompressorOutputs(Compressor* compressor, int num_samples, poly_float* dest);

    bool was_low_enabled_ = false;
    bool was_high_enabled_ = false;

    // Control outputs for internal compressor connections
    Output low_band_upper_ratio_;
    Output band_high_upper_ratio_;
    Output low_band_lower_ratio_;
    Output band_high_lower_ratio_;
    Output low_band_upper_threshold_;
    Output band_high_upper_threshold_;
    Output low_band_lower_threshold_;
    Output band_high_lower_threshold_;
    Output low_band_output_gain_;
    Output band_high_output_gain_;

    LinkwitzRileyFilter low_band_filter_;
    LinkwitzRileyFilter band_high_filter_;

    Compressor low_band_compressor_;
    Compressor band_high_compressor_;

    float sample_rate_ = 44100.0f;

    Input inputs[kNumInputs];
    Output outputs[kNumOutputs];
};

} // namespace spectral