#include "spectral/delay.h"

namespace spectral {

template<class MemoryType>
void Delay<MemoryType>::processWithInput(const poly_float* audio_in, int num_samples) {
    if (!input(kAudio).source) return;

    poly_float current_wet = wet_;
    poly_float current_dry = dry_;
    poly_float current_feedback = feedback_;
    poly_float current_period = period_;
    poly_float current_filter_gain = filter_gain_;
    poly_float current_low_coefficient = low_coefficient_;
    poly_float current_high_coefficient = high_coefficient_;

    poly_float target_frequency = input(kFrequency).source ? input(kFrequency).source->data()[0] : poly_splat(2.0f);

    int style_int = input(kStyle).source ? static_cast<int>(input(kStyle).source->data()[0][0]) : kStereo;
    style_int = futils::clamp(style_int, 0, kNumStyles - 1);
    Style style = static_cast<Style>(style_int);

    if (style == kStereo || style == kPingPong || style == kMidPingPong) {
        poly_float freq_aux = input(kFrequencyAux).source ? input(kFrequencyAux).source->data()[0] : poly_splat(0.0f);
        target_frequency = futils::maskLoad(target_frequency, freq_aux, kRightMask);
    }

    poly_float decay = futils::exp_half(poly_splat(static_cast<float>(num_samples) / (kDelayHalfLife * sample_rate_)));
    last_frequency_ = futils::interpolate(target_frequency, last_frequency_, decay);

    poly_float wet = input(kWet).source ? futils::clamp(input(kWet).source->data()[0], poly_zero(), poly_splat(1.0f)) : poly_zero();
    wet_ = futils::equalPowerFade(wet);
    dry_ = futils::equalPowerFadeInverse(wet);
    feedback_ = input(kFeedback).source ? futils::clamp(input(kFeedback).source->data()[0], poly_splat(-1.0f), poly_splat(1.0f)) : poly_zero();

    poly_float samples = poly_div(poly_splat(sample_rate_), last_frequency_);

    if (style == kMidPingPong) {
        samples = poly_add(samples, poly_bitwise_and(swapStereo(samples), kLeftMask));
    }
    if (style == kPingPong) {
        current_feedback = futils::maskLoad(current_feedback, poly_splat(1.0f), kRightMask);
        feedback_ = futils::maskLoad(feedback_, poly_splat(1.0f), kRightMask);
    }

    int max_period = memory_->getMaxPeriod();
    period_ = futils::clamp(samples, poly_splat(3.0f), poly_splat(static_cast<float>(max_period)));
    period_ = futils::interpolate(current_period, period_, poly_splat(0.5f));

    poly_float filter_cutoff = input(kFilterCutoff).source ? input(kFilterCutoff).source->data()[0] : poly_splat(127.0f);
    poly_float filter_radius = getFilterRadius(input(kFilterSpread).source ? input(kFilterSpread).source->data()[0] : poly_zero());

    poly_float low_frequency = futils::midiNoteToFrequency(poly_add(filter_cutoff, filter_radius));
    float min_nyquist = sample_rate_ * futils::kMinNyquistMult;
    low_frequency = futils::clamp(low_frequency, poly_splat(1.0f), poly_splat(min_nyquist));
    low_coefficient_ = OnePoleFilterT<>::computeCoefficient(low_frequency, sample_rate_);

    poly_float high_frequency = futils::midiNoteToFrequency(poly_sub(filter_cutoff, filter_radius));
    high_frequency = futils::clamp(high_frequency, poly_splat(1.0f), poly_splat(min_nyquist));
    high_coefficient_ = OnePoleFilterT<>::computeCoefficient(high_frequency, sample_rate_);

    filter_gain_ = poly_add(poly_div(high_frequency, low_frequency), poly_splat(1.0f));

    poly_float damping = input(kDamping).source ? futils::clamp(input(kDamping).source->data()[0], poly_zero(), poly_splat(1.0f)) : poly_zero();
    poly_float damping_note = futils::interpolate(poly_splat(kMinDampNote), poly_splat(kMaxDampNote), damping);
    poly_float damping_frequency = futils::midiNoteToFrequency(damping_note);

    switch (style) {
        case kMono:
        case kStereo:
            process(audio_in, num_samples, current_period, current_feedback, current_filter_gain,
                    current_low_coefficient, current_high_coefficient, current_wet, current_dry);
            break;
        case kPingPong:
            processMonoPingPong(audio_in, num_samples, current_period, current_feedback, current_filter_gain,
                                current_low_coefficient, current_high_coefficient, current_wet, current_dry);
            break;
        case kMidPingPong:
            processPingPong(audio_in, num_samples, current_period, current_feedback, current_filter_gain,
                            current_low_coefficient, current_high_coefficient, current_wet, current_dry);
            break;
        case kClampedDampened:
            damping_frequency = futils::clamp(damping_frequency, poly_splat(1.0f), poly_splat(min_nyquist));
            low_coefficient_ = OnePoleFilterT<>::computeCoefficient(damping_frequency, sample_rate_);
            processDamped(audio_in, num_samples, current_period, current_feedback,
                          current_low_coefficient, current_wet, current_dry);
            break;
        case kUnclampedUnfiltered:
            processCleanUnfiltered(audio_in, num_samples, current_period, current_feedback, current_wet, current_dry);
            break;
        default:
            processUnfiltered(audio_in, num_samples, current_period, current_feedback, current_wet, current_dry);
            break;
    }
}

template<class MemoryType>
void Delay<MemoryType>::processCleanUnfiltered(const poly_float* audio_in, int num_samples,
                                               poly_float current_period, poly_float current_feedback,
                                               poly_float current_wet, poly_float current_dry) {
    poly_float tick_increment = poly_splat(1.0f / num_samples);
    poly_float delta_wet = poly_mul(poly_sub(wet_, current_wet), tick_increment);
    poly_float delta_dry = poly_mul(poly_sub(dry_, current_dry), tick_increment);
    poly_float delta_feedback = poly_mul(poly_sub(feedback_, current_feedback), tick_increment);
    poly_float delta_period = poly_mul(poly_sub(period_, current_period), tick_increment);

    poly_float* dest = output(0).data();

    for (int i = 0; i < num_samples; ++i) {
        current_feedback = poly_add(current_feedback, delta_feedback);
        current_wet = poly_add(current_wet, delta_wet);
        current_dry = poly_add(current_dry, delta_dry);

        dest[i] = tickCleanUnfiltered(audio_in[i], current_period, current_feedback, current_wet, current_dry);
        current_period = poly_add(current_period, delta_period);
    }
}

template<class MemoryType>
void Delay<MemoryType>::processUnfiltered(const poly_float* audio_in, int num_samples,
                                          poly_float current_period, poly_float current_feedback,
                                          poly_float current_wet, poly_float current_dry) {
    poly_float tick_increment = poly_splat(1.0f / num_samples);
    poly_float delta_wet = poly_mul(poly_sub(wet_, current_wet), tick_increment);
    poly_float delta_dry = poly_mul(poly_sub(dry_, current_dry), tick_increment);
    poly_float delta_feedback = poly_mul(poly_sub(feedback_, current_feedback), tick_increment);
    poly_float delta_period = poly_mul(poly_sub(period_, current_period), tick_increment);

    poly_float* dest = output(0).data();

    for (int i = 0; i < num_samples; ++i) {
        current_feedback = poly_add(current_feedback, delta_feedback);
        current_wet = poly_add(current_wet, delta_wet);
        current_dry = poly_add(current_dry, delta_dry);

        dest[i] = tickUnfiltered(audio_in[i], current_period, current_feedback, current_wet, current_dry);
        current_period = poly_add(current_period, delta_period);
    }
}

template<class MemoryType>
void Delay<MemoryType>::process(const poly_float* audio_in, int num_samples,
                                poly_float current_period, poly_float current_feedback,
                                poly_float current_filter_gain,
                                poly_float current_low_coefficient, poly_float current_high_coefficient,
                                poly_float current_wet, poly_float current_dry) {
    poly_float tick_increment = poly_splat(1.0f / num_samples);
    poly_float delta_wet = poly_mul(poly_sub(wet_, current_wet), tick_increment);
    poly_float delta_dry = poly_mul(poly_sub(dry_, current_dry), tick_increment);
    poly_float delta_feedback = poly_mul(poly_sub(feedback_, current_feedback), tick_increment);
    poly_float delta_period = poly_mul(poly_sub(period_, current_period), tick_increment);
    poly_float delta_filter_gain = poly_mul(poly_sub(filter_gain_, current_filter_gain), tick_increment);
    poly_float delta_low_coefficient = poly_mul(poly_sub(low_coefficient_, current_low_coefficient), tick_increment);
    poly_float delta_high_coefficient = poly_mul(poly_sub(high_coefficient_, current_high_coefficient), tick_increment);

    poly_float* dest = output(0).data();

    for (int i = 0; i < num_samples; ++i) {
        current_feedback = poly_add(current_feedback, delta_feedback);
        current_wet = poly_add(current_wet, delta_wet);
        current_dry = poly_add(current_dry, delta_dry);
        current_filter_gain = poly_add(current_filter_gain, delta_filter_gain);
        current_low_coefficient = poly_add(current_low_coefficient, delta_low_coefficient);
        current_high_coefficient = poly_add(current_high_coefficient, delta_high_coefficient);

        dest[i] = tick(audio_in[i], current_period, current_feedback, current_filter_gain,
                       current_low_coefficient, current_high_coefficient, current_wet, current_dry);

        current_period = poly_add(current_period, delta_period);
    }
}

template<class MemoryType>
void Delay<MemoryType>::processDamped(const poly_float* audio_in, int num_samples,
                                      poly_float current_period, poly_float current_feedback,
                                      poly_float current_low_coefficient,
                                      poly_float current_wet, poly_float current_dry) {
    poly_float tick_increment = poly_splat(1.0f / num_samples);
    poly_float delta_wet = poly_mul(poly_sub(wet_, current_wet), tick_increment);
    poly_float delta_dry = poly_mul(poly_sub(dry_, current_dry), tick_increment);
    poly_float delta_feedback = poly_mul(poly_sub(feedback_, current_feedback), tick_increment);
    poly_float delta_period = poly_mul(poly_sub(period_, current_period), tick_increment);
    poly_float delta_low_coefficient = poly_mul(poly_sub(low_coefficient_, current_low_coefficient), tick_increment);

    poly_float* dest = output(0).data();

    for (int i = 0; i < num_samples; ++i) {
        current_feedback = poly_add(current_feedback, delta_feedback);
        current_wet = poly_add(current_wet, delta_wet);
        current_dry = poly_add(current_dry, delta_dry);
        current_low_coefficient = poly_add(current_low_coefficient, delta_low_coefficient);

        dest[i] = tickDamped(audio_in[i], current_period, current_feedback,
                             current_low_coefficient, current_wet, current_dry);

        current_period = poly_add(current_period, delta_period);
    }
}

template<class MemoryType>
void Delay<MemoryType>::processPingPong(const poly_float* audio_in, int num_samples,
                                        poly_float current_period, poly_float current_feedback,
                                        poly_float current_filter_gain,
                                        poly_float current_low_coefficient, poly_float current_high_coefficient,
                                        poly_float current_wet, poly_float current_dry) {
    poly_float tick_increment = poly_splat(1.0f / num_samples);
    poly_float delta_wet = poly_mul(poly_sub(wet_, current_wet), tick_increment);
    poly_float delta_dry = poly_mul(poly_sub(dry_, current_dry), tick_increment);
    poly_float delta_feedback = poly_mul(poly_sub(feedback_, current_feedback), tick_increment);
    poly_float delta_period = poly_mul(poly_sub(period_, current_period), tick_increment);
    poly_float delta_filter_gain = poly_mul(poly_sub(filter_gain_, current_filter_gain), tick_increment);
    poly_float delta_low_coefficient = poly_mul(poly_sub(low_coefficient_, current_low_coefficient), tick_increment);
    poly_float delta_high_coefficient = poly_mul(poly_sub(high_coefficient_, current_high_coefficient), tick_increment);

    poly_float* dest = output(0).data();

    for (int i = 0; i < num_samples; ++i) {
        current_feedback = poly_add(current_feedback, delta_feedback);
        current_wet = poly_add(current_wet, delta_wet);
        current_dry = poly_add(current_dry, delta_dry);
        current_filter_gain = poly_add(current_filter_gain, delta_filter_gain);
        current_low_coefficient = poly_add(current_low_coefficient, delta_low_coefficient);
        current_high_coefficient = poly_add(current_high_coefficient, delta_high_coefficient);

        dest[i] = tickPingPong(audio_in[i], current_period, current_feedback, current_filter_gain,
                               current_low_coefficient, current_high_coefficient, current_wet, current_dry);

        current_period = poly_add(current_period, delta_period);
    }
}

template<class MemoryType>
void Delay<MemoryType>::processMonoPingPong(const poly_float* audio_in, int num_samples,
                                            poly_float current_period, poly_float current_feedback,
                                            poly_float current_filter_gain,
                                            poly_float current_low_coefficient, poly_float current_high_coefficient,
                                            poly_float current_wet, poly_float current_dry) {
    poly_float tick_increment = poly_splat(1.0f / num_samples);
    poly_float delta_wet = poly_mul(poly_sub(wet_, current_wet), tick_increment);
    poly_float delta_dry = poly_mul(poly_sub(dry_, current_dry), tick_increment);
    poly_float delta_feedback = poly_mul(poly_sub(feedback_, current_feedback), tick_increment);
    poly_float delta_period = poly_mul(poly_sub(period_, current_period), tick_increment);
    poly_float delta_filter_gain = poly_mul(poly_sub(filter_gain_, current_filter_gain), tick_increment);
    poly_float delta_low_coefficient = poly_mul(poly_sub(low_coefficient_, current_low_coefficient), tick_increment);
    poly_float delta_high_coefficient = poly_mul(poly_sub(high_coefficient_, current_high_coefficient), tick_increment);

    poly_float* dest = output(0).data();

    for (int i = 0; i < num_samples; ++i) {
        current_feedback = poly_add(current_feedback, delta_feedback);
        current_wet = poly_add(current_wet, delta_wet);
        current_dry = poly_add(current_dry, delta_dry);
        current_filter_gain = poly_add(current_filter_gain, delta_filter_gain);
        current_low_coefficient = poly_add(current_low_coefficient, delta_low_coefficient);
        current_high_coefficient = poly_add(current_high_coefficient, delta_high_coefficient);

        dest[i] = tickMonoPingPong(audio_in[i], current_period, current_feedback, current_filter_gain,
                                   current_low_coefficient, current_high_coefficient, current_wet, current_dry);

        current_period = poly_add(current_period, delta_period);
    }
}

template<class MemoryType>
FORCE_INLINE poly_float Delay<MemoryType>::tickCleanUnfiltered(poly_float audio_in, poly_float period,
                                                               poly_float feedback,
                                                               poly_float wet, poly_float dry) {
    poly_float read = memory_->get(period);
    memory_->push(poly_add(audio_in, poly_mul(read, feedback)));
    return poly_add(poly_mul(dry, audio_in), poly_mul(wet, read));
}

template<class MemoryType>
FORCE_INLINE poly_float Delay<MemoryType>::tickUnfiltered(poly_float audio_in, poly_float period,
                                                          poly_float feedback,
                                                          poly_float wet, poly_float dry) {
    poly_float read = memory_->get(period);
    memory_->push(saturate(poly_add(audio_in, poly_mul(read, feedback))));
    return poly_add(poly_mul(dry, audio_in), poly_mul(wet, read));
}

template<class MemoryType>
FORCE_INLINE poly_float Delay<MemoryType>::tick(poly_float audio_in, poly_float period, poly_float feedback,
                                                poly_float filter_gain, poly_float low_coefficient,
                                                poly_float high_coefficient,
                                                poly_float wet, poly_float dry) {
    poly_float read = memory_->get(period);
    poly_float write_raw_value = saturateLarge(poly_add(audio_in, poly_mul(read, feedback)));
    poly_float low_pass_result = low_pass_.tickBasic(poly_mul(write_raw_value, filter_gain), low_coefficient);
    poly_float second_pass_result = high_pass_.tickBasic(low_pass_result, high_coefficient);
    memory_->push(poly_sub(low_pass_result, second_pass_result));
    return poly_add(poly_mul(dry, audio_in), poly_mul(wet, read));
}

template<class MemoryType>
FORCE_INLINE poly_float Delay<MemoryType>::tickDamped(poly_float audio_in, poly_float period,
                                                      poly_float feedback, poly_float low_coefficient,
                                                      poly_float wet, poly_float dry) {
    poly_float read = memory_->get(period);
    poly_float write_raw_value = saturateLarge(poly_add(audio_in, poly_mul(read, feedback)));
    poly_float low_pass_result = low_pass_.tickBasic(write_raw_value, low_coefficient);
    memory_->push(low_pass_result);
    return poly_add(poly_mul(dry, audio_in), poly_mul(wet, read));
}

template<class MemoryType>
FORCE_INLINE poly_float Delay<MemoryType>::tickPingPong(poly_float audio_in, poly_float period, poly_float feedback,
                                                        poly_float filter_gain, poly_float low_coefficient,
                                                        poly_float high_coefficient,
                                                        poly_float wet, poly_float dry) {
    poly_float read = memory_->get(period);
    poly_float write_raw_value = swapStereo(saturateLarge(poly_add(audio_in, poly_mul(read, feedback))));
    poly_float low_pass_result = low_pass_.tickBasic(poly_mul(write_raw_value, filter_gain), low_coefficient);
    poly_float second_pass_result = high_pass_.tickBasic(low_pass_result, high_coefficient);
    memory_->push(poly_sub(low_pass_result, second_pass_result));
    return poly_add(poly_mul(dry, audio_in), poly_mul(wet, read));
}

template<class MemoryType>
FORCE_INLINE poly_float Delay<MemoryType>::tickMonoPingPong(poly_float audio_in, poly_float period,
                                                            poly_float feedback,
                                                            poly_float filter_gain, poly_float low_coefficient,
                                                            poly_float high_coefficient,
                                                            poly_float wet, poly_float dry) {
    poly_float read = memory_->get(period);
    poly_float mono_in = poly_mul(poly_add(audio_in, swapStereo(audio_in)), poly_splat(1.0f / kSqrt2));
    // Keep only left channel for mono processing (kLeftMask = [1,0,1,0])
    mono_in = poly_bitwise_and(mono_in, kLeftMask);

    poly_float write_raw_value = swapStereo(saturateLarge(poly_add(mono_in, poly_mul(read, feedback))));
    poly_float low_pass_result = low_pass_.tickBasic(poly_mul(write_raw_value, filter_gain), low_coefficient);
    poly_float second_pass_result = high_pass_.tickBasic(low_pass_result, high_coefficient);
    memory_->push(poly_sub(low_pass_result, second_pass_result));
    return poly_add(poly_mul(dry, audio_in), poly_mul(wet, read));
}

template class Delay<StereoMemory>;
template class Delay<Memory>;

} // namespace spectral