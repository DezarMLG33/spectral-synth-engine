#include "spectral/compressor.h"
#include "spectral/futils.h"
#include "spectral/poly_values.h"

namespace spectral {

Compressor::Compressor(float base_attack_ms_first, float base_release_ms_first,
                       float base_attack_ms_second, float base_release_ms_second) : Processor() {
    for (int i = 0; i < kNumOutputs; ++i) {
        outputs[i].resize(kMaxBufferSizeOS);
    }

    poly_float first_attack = poly_splat(base_attack_ms_first);
    poly_float second_attack = poly_splat(base_attack_ms_second);
    base_attack_ms_ = futils::maskLoad(second_attack, first_attack, kFirstMask);

    poly_float first_release = poly_splat(base_release_ms_first);
    poly_float second_release = poly_splat(base_release_ms_second);
    base_release_ms_ = futils::maskLoad(second_release, first_release, kFirstMask);

    output_mult_ = poly_zero();
    mix_ = poly_zero();
}

void Compressor::process(int num_samples) {
    const poly_float* audio_in = input(kAudio).source->data();
    processRms(audio_in, num_samples);

    input_mean_squared_ = computeMeanSquared(audio_in, num_samples, input_mean_squared_);
    output_mean_squared_ = computeMeanSquared(output(kAudioOut).data(), num_samples, output_mean_squared_);
    scaleOutput(audio_in, num_samples);
}

void Compressor::processRms(const poly_float* audio_in, int num_samples) {
    poly_float* audio_out = output(kAudioOut).data();

    float samples_per_ms = sample_rate_ / kMsPerSec;
    poly_float attack_mult = poly_mul(base_attack_ms_, poly_splat(samples_per_ms));
    poly_float release_mult = poly_mul(base_release_ms_, poly_splat(samples_per_ms));

    poly_float attack_exponent = poly_mul(poly_sub(poly_splat(8.0f), poly_splat(4.0f)), futils::clamp(input(kAttack).source->data()[0], 0.0f, 1.0f));
    poly_float release_exponent = poly_mul(poly_sub(poly_splat(8.0f), poly_splat(4.0f)), futils::clamp(input(kRelease).source->data()[0], 0.0f, 1.0f));

    poly_float envelope_attack_samples = poly_mul(futils::exp(attack_exponent), attack_mult);
    poly_float envelope_release_samples = poly_mul(futils::exp(release_exponent), release_mult);

    envelope_attack_samples = futils::max(envelope_attack_samples, kMinSampleEnvelope);
    envelope_release_samples = futils::max(envelope_release_samples, kMinSampleEnvelope);

    poly_float attack_scale = poly_div(poly_splat(1.0f), poly_add(envelope_attack_samples, poly_splat(1.0f)));
    poly_float release_scale = poly_div(poly_splat(1.0f), poly_add(envelope_release_samples, poly_splat(1.0f)));

    poly_float upper_threshold = futils::clamp(input(kUpperThreshold).source->data()[0], kMinThreshold, kMaxThreshold);
    upper_threshold = futils::dbToMagnitude(upper_threshold);
    upper_threshold = poly_mul(upper_threshold, upper_threshold);

    poly_float lower_threshold = futils::clamp(input(kLowerThreshold).source->data()[0], kMinThreshold, kMaxThreshold);
    lower_threshold = futils::dbToMagnitude(lower_threshold);
    lower_threshold = poly_mul(lower_threshold, lower_threshold);

    poly_float upper_ratio = poly_mul(futils::clamp(input(kUpperRatio).source->data()[0], 0.0f, 1.0f), poly_splat(0.5f));
    poly_float lower_ratio = poly_mul(futils::clamp(input(kLowerRatio).source->data()[0], -1.0f, 1.0f), poly_splat(0.5f));

    poly_float low_enveloped_mean_squared = low_enveloped_mean_squared_;
    poly_float high_enveloped_mean_squared = high_enveloped_mean_squared_;

    for (int i = 0; i < num_samples; ++i) {
        poly_float sample = audio_in[i];
        poly_float sample_squared = poly_mul(sample, sample);

        // High envelope (upper threshold / compression)
        poly_float high_attack_mask = poly_gt(sample_squared, high_enveloped_mean_squared);
        poly_float high_samples = futils::maskLoad(envelope_release_samples, envelope_attack_samples, high_attack_mask);
        poly_float high_scale = futils::maskLoad(release_scale, attack_scale, high_attack_mask);

        high_enveloped_mean_squared = poly_mul(poly_add(sample_squared, poly_mul(high_enveloped_mean_squared, high_samples)), high_scale);
        high_enveloped_mean_squared = futils::max(high_enveloped_mean_squared, upper_threshold);

        poly_float upper_mag_delta = poly_div(upper_threshold, high_enveloped_mean_squared);
        poly_float upper_mult = futils::pow(upper_mag_delta, upper_ratio);

        // Low envelope (lower threshold / expansion)
        poly_float low_attack_mask = poly_gt(sample_squared, low_enveloped_mean_squared);
        poly_float low_samples = futils::maskLoad(envelope_release_samples, envelope_attack_samples, low_attack_mask);
        poly_float low_scale = futils::maskLoad(release_scale, attack_scale, low_attack_mask);

        low_enveloped_mean_squared = poly_mul(poly_add(sample_squared, poly_mul(low_enveloped_mean_squared, low_samples)), low_scale);
        low_enveloped_mean_squared = futils::min(low_enveloped_mean_squared, lower_threshold);

        poly_float lower_mag_delta = poly_div(lower_threshold, low_enveloped_mean_squared);
        poly_float lower_mult = futils::pow(lower_mag_delta, lower_ratio);

        poly_float gain_compression = futils::clamp(poly_mul(upper_mult, lower_mult), 0.0f, kMaxExpandMult);
        audio_out[i] = poly_mul(gain_compression, sample);
    }

    low_enveloped_mean_squared_ = low_enveloped_mean_squared;
    high_enveloped_mean_squared_ = high_enveloped_mean_squared;
}

void Compressor::scaleOutput(const poly_float* audio_input, int num_samples) {
    poly_float* audio_out = output(kAudioOut).data();

    poly_float current_output_mult = output_mult_;
    poly_float gain = futils::clamp(input(kOutputGain).source->data()[0], kMinGain, kMaxGain);
    output_mult_ = futils::dbToMagnitude(gain);
    poly_float delta_output_mult = poly_mul(poly_sub(output_mult_, current_output_mult), poly_splat(1.0f / num_samples));

    poly_float current_mix = mix_;
    mix_ = futils::clamp(input(kMix).source->data()[0], 0.0f, 1.0f);
    poly_float delta_mix = poly_mul(poly_sub(mix_, current_mix), poly_splat(1.0f / num_samples));

    for (int i = 0; i < num_samples; ++i) {
        current_output_mult = poly_add(current_output_mult, delta_output_mult);
        current_mix = poly_add(current_mix, delta_mix);
        audio_out[i] = futils::interpolate(audio_input[i], poly_mul(audio_out[i], current_output_mult), current_mix);
    }
}

poly_float Compressor::computeMeanSquared(const poly_float* audio_in, int num_samples, poly_float mean_squared) {
    int rms_samples = static_cast<int>(kRmsTime * sample_rate_);
    float rms_adjusted = rms_samples - 1.0f;
    float input_scale = 1.0f / rms_samples;

    for (int i = 0; i < num_samples; ++i) {
        poly_float sample = audio_in[i];
        poly_float sample_squared = poly_mul(sample, sample);
        mean_squared = poly_mul(poly_add(poly_mul(mean_squared, poly_splat(rms_adjusted)), sample_squared), poly_splat(input_scale));
    }
    return mean_squared;
}

// ============================================================================
// MultibandCompressor Implementation
// ============================================================================

MultibandCompressor::MultibandCompressor() : Processor(),
    low_band_filter_(120.0f), band_high_filter_(2500.0f),
    low_band_compressor_(kLowAttackMs, kLowReleaseMs, kBandAttackMs, kBandReleaseMs),
    band_high_compressor_(kBandAttackMs, kBandReleaseMs, kHighAttackMs, kHighReleaseMs) {
    for (int i = 0; i < kNumOutputs; ++i) {
        outputs[i].resize(kMaxBufferSizeOS);
    }

    low_band_upper_ratio_.resize(1);
    band_high_upper_ratio_.resize(1);
    low_band_lower_ratio_.resize(1);
    band_high_lower_ratio_.resize(1);
    low_band_upper_threshold_.resize(1);
    band_high_upper_threshold_.resize(1);
    low_band_lower_threshold_.resize(1);
    band_high_lower_threshold_.resize(1);
    low_band_output_gain_.resize(1);
    band_high_output_gain_.resize(1);

    was_low_enabled_ = false;
    was_high_enabled_ = false;

    // Connect internal compressors to control outputs
    low_band_compressor_.input(Compressor::kUpperThreshold).source = &low_band_upper_threshold_;
    low_band_compressor_.input(Compressor::kLowerThreshold).source = &low_band_lower_threshold_;
    low_band_compressor_.input(Compressor::kUpperRatio).source = &low_band_upper_ratio_;
    low_band_compressor_.input(Compressor::kLowerRatio).source = &low_band_lower_ratio_;
    low_band_compressor_.input(Compressor::kOutputGain).source = &low_band_output_gain_;

    band_high_compressor_.input(Compressor::kUpperThreshold).source = &band_high_upper_threshold_;
    band_high_compressor_.input(Compressor::kLowerThreshold).source = &band_high_lower_threshold_;
    band_high_compressor_.input(Compressor::kUpperRatio).source = &band_high_upper_ratio_;
    band_high_compressor_.input(Compressor::kLowerRatio).source = &band_high_lower_ratio_;
    band_high_compressor_.input(Compressor::kOutputGain).source = &band_high_output_gain_;
}

void MultibandCompressor::packFilterOutput(LinkwitzRileyFilter* filter, int num_samples, poly_float* dest) {
    const poly_float* low_output = filter->output(LinkwitzRileyFilter::kAudioLow).data();
    const poly_float* high_output = filter->output(LinkwitzRileyFilter::kAudioHigh).data();

    for (int i = 0; i < num_samples; ++i) {
        poly_float low_sample = low_output[i];
        poly_float high_sample = swapVoices(high_output[i]);
        dest[i] = futils::maskLoad(high_sample, low_sample, kFirstMask);
    }
}

void MultibandCompressor::packLowBandCompressor(int num_samples, poly_float* dest) {
    const poly_float* low_output = band_high_filter_.output(LinkwitzRileyFilter::kAudioLow).data();
    const poly_float* high_output = band_high_filter_.output(LinkwitzRileyFilter::kAudioHigh).data();

    for (int i = 0; i < num_samples; ++i) {
        poly_float low_band_sample = low_output[i];
        poly_float low_high_sample = poly_bitwise_and(high_output[i], kFirstMask);
        dest[i] = poly_add(low_band_sample, low_high_sample);
    }
}

void MultibandCompressor::writeAllCompressorOutputs(int num_samples, poly_float* dest) {
    const poly_float* low_band_output = low_band_compressor_.output(Compressor::kAudioOut).data();
    const poly_float* high_output = band_high_compressor_.output(Compressor::kAudioOut).data();

    for (int i = 0; i < num_samples; ++i) {
        poly_float low_band_sample = low_band_output[i];
        low_band_sample = poly_add(low_band_sample, swapVoices(low_band_sample));
        poly_float high_sample = swapVoices(high_output[i]);
        dest[i] = poly_add(low_band_sample, high_sample);
    }
}

void MultibandCompressor::writeCompressorOutputs(Compressor* compressor, int num_samples, poly_float* dest) {
    const poly_float* compressor_output = compressor->output(Compressor::kAudioOut).data();

    for (int i = 0; i < num_samples; ++i) {
        poly_float sample = compressor_output[i];
        dest[i] = poly_add(sample, swapVoices(sample));
    }
}

void MultibandCompressor::process(int num_samples) {
    // Wire external inputs to internal compressor inputs
    low_band_compressor_.input(Compressor::kAttack).source = input(kAttack).source;
    low_band_compressor_.input(Compressor::kRelease).source = input(kRelease).source;
    low_band_compressor_.input(Compressor::kMix).source = input(kMix).source;

    band_high_compressor_.input(Compressor::kAttack).source = input(kAttack).source;
    band_high_compressor_.input(Compressor::kRelease).source = input(kRelease).source;
    band_high_compressor_.input(Compressor::kMix).source = input(kMix).source;

    const poly_float* audio_in = input(kAudio).source->data();
    int enabled_bands = static_cast<int>(poly_get_lane(input(kEnabledBands).source->data()[0], 0));
    bool low_enabled = (enabled_bands == kMultiband || enabled_bands == kLowBand);
    bool high_enabled = (enabled_bands == kMultiband || enabled_bands == kHighBand);

    // Pack control values using maskLoad
    low_band_upper_threshold_.data()[0] = futils::maskLoad(input(kBandUpperThreshold).source->data()[0],
                                                           input(kLowUpperThreshold).source->data()[0], kFirstMask);
    band_high_upper_threshold_.data()[0] = futils::maskLoad(input(kHighUpperThreshold).source->data()[0],
                                                            input(kBandUpperThreshold).source->data()[0], kFirstMask);
    low_band_lower_threshold_.data()[0] = futils::maskLoad(input(kBandLowerThreshold).source->data()[0],
                                                           input(kLowLowerThreshold).source->data()[0], kFirstMask);
    band_high_lower_threshold_.data()[0] = futils::maskLoad(input(kHighLowerThreshold).source->data()[0],
                                                            input(kBandLowerThreshold).source->data()[0], kFirstMask);
    low_band_upper_ratio_.data()[0] = futils::maskLoad(input(kBandUpperRatio).source->data()[0],
                                                       input(kLowUpperRatio).source->data()[0], kFirstMask);
    band_high_upper_ratio_.data()[0] = futils::maskLoad(input(kHighUpperRatio).source->data()[0],
                                                        input(kBandUpperRatio).source->data()[0], kFirstMask);
    low_band_lower_ratio_.data()[0] = futils::maskLoad(input(kBandLowerRatio).source->data()[0],
                                                       input(kLowLowerRatio).source->data()[0], kFirstMask);
    band_high_lower_ratio_.data()[0] = futils::maskLoad(input(kHighLowerRatio).source->data()[0],
                                                        input(kBandLowerRatio).source->data()[0], kFirstMask);

    low_band_output_gain_.data()[0] = futils::maskLoad(input(kBandOutputGain).source->data()[0],
                                                       input(kLowOutputGain).source->data()[0], kFirstMask);
    band_high_output_gain_.data()[0] = futils::maskLoad(input(kHighOutputGain).source->data()[0],
                                                        input(kBandOutputGain).source->data()[0], kFirstMask);

    if (low_enabled != was_low_enabled_ || high_enabled != was_high_enabled_) {
        low_band_filter_.reset(poly_splat(1.0f));
        band_high_filter_.reset(poly_splat(1.0f));
        low_band_compressor_.reset();
        band_high_compressor_.reset();
        was_low_enabled_ = low_enabled;
        was_high_enabled_ = high_enabled;
    }

    poly_float* audio_out = output(kAudioOut).data();

    if (low_enabled && high_enabled) {
        low_band_filter_.input(LinkwitzRileyFilter::kAudio).source = input(kAudio).source;
        low_band_filter_.process(num_samples);
        packFilterOutput(&low_band_filter_, num_samples, audio_out);

        Output temp_audio_out;
        temp_audio_out.buffer = audio_out;
        temp_audio_out.num_samples = num_samples;
        band_high_filter_.input(LinkwitzRileyFilter::kAudio).source = &temp_audio_out;
        band_high_filter_.process(num_samples);
        packLowBandCompressor(num_samples, audio_out);

        low_band_compressor_.input(Compressor::kAudio).source = &temp_audio_out;
        low_band_compressor_.process(num_samples);
        band_high_compressor_.input(Compressor::kAudio).source = &band_high_filter_.output(LinkwitzRileyFilter::kAudioHigh);
        band_high_compressor_.process(num_samples);
        writeAllCompressorOutputs(num_samples, audio_out);
    }
    else if (low_enabled) {
        low_band_filter_.input(LinkwitzRileyFilter::kAudio).source = input(kAudio).source;
        low_band_filter_.process(num_samples);
        packFilterOutput(&low_band_filter_, num_samples, audio_out);

        Output temp_audio_out;
        temp_audio_out.buffer = audio_out;
        temp_audio_out.num_samples = num_samples;
        low_band_compressor_.input(Compressor::kAudio).source = &temp_audio_out;
        low_band_compressor_.process(num_samples);
        writeCompressorOutputs(&low_band_compressor_, num_samples, audio_out);
    }
    else if (high_enabled) {
        band_high_filter_.input(LinkwitzRileyFilter::kAudio).source = input(kAudio).source;
        band_high_filter_.process(num_samples);
        packFilterOutput(&band_high_filter_, num_samples, audio_out);

        Output temp_audio_out;
        temp_audio_out.buffer = audio_out;
        temp_audio_out.num_samples = num_samples;
        band_high_compressor_.input(Compressor::kAudio).source = &temp_audio_out;
        band_high_compressor_.process(num_samples);
        writeCompressorOutputs(&band_high_compressor_, num_samples, audio_out);
    }
    else {
        band_high_compressor_.input(Compressor::kAudio).source = input(kAudio).source;
        band_high_compressor_.process(num_samples);
        copyBuffer(audio_out, band_high_compressor_.output(Compressor::kAudioOut).data(), num_samples);
    }

    // Output mean squared values for metering
    poly_float low_band_input_ms = low_band_compressor_.getInputMeanSquared();
    poly_float band_high_input_ms = band_high_compressor_.getInputMeanSquared();
    poly_float low_band_output_ms = low_band_compressor_.getOutputMeanSquared();
    poly_float band_high_output_ms = band_high_compressor_.getOutputMeanSquared();

    output(kLowInputMeanSquared).data()[0] = low_band_input_ms;
    output(kLowOutputMeanSquared).data()[0] = low_band_output_ms;

    if (low_enabled) {
        output(kBandInputMeanSquared).data()[0] = swapVoices(low_band_input_ms);
        output(kBandOutputMeanSquared).data()[0] = swapVoices(low_band_output_ms);
    }
    else {
        output(kBandInputMeanSquared).data()[0] = band_high_input_ms;
        output(kBandOutputMeanSquared).data()[0] = band_high_output_ms;
    }

    output(kHighInputMeanSquared).data()[0] = swapVoices(band_high_input_ms);
    output(kHighOutputMeanSquared).data()[0] = swapVoices(band_high_output_ms);
}

} // namespace spectral