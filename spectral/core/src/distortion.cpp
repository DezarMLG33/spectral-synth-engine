#include "spectral/distortion.h"
#include "spectral/poly_values.h"

#include <climits>

namespace spectral {

namespace {

FORCE_INLINE poly_float linearFold(poly_float value, poly_float drive) {
    poly_float adjust = poly_mul_add(value, drive, poly_splat(0.75f));
    poly_float range = mod(adjust);
    return poly_sub(poly_abs(poly_mul_add(range, poly_splat(-4.0f), poly_splat(2.0f))), poly_splat(1.0f));
}

FORCE_INLINE poly_float sinFold(poly_float value, poly_float drive) {
    poly_float adjust = poly_mul_add(value, drive, poly_splat(0.5f));
    poly_float range = mod(adjust);
    return futils::sin1(range);
}

FORCE_INLINE poly_float softClip(poly_float value, poly_float drive) {
    return futils::tanh(poly_mul(value, drive));
}

FORCE_INLINE poly_float hardClip(poly_float value, poly_float drive) {
    return futils::clamp(poly_mul(value, drive), poly_splat(-1.0f), poly_splat(1.0f));
}

FORCE_INLINE poly_float bitCrush(poly_float value, poly_float drive) {
    return poly_mul(round(poly_div(value, drive)), drive);
}

FORCE_INLINE int compactAudio(poly_float* audio_out, const poly_float* audio_in, int num_samples) {
    int num_full = num_samples / 2;
    for (int i = 0; i < num_full; ++i) {
        int in_index = 2 * i;
        audio_out[i] = compactFirstVoices(audio_in[in_index], audio_in[in_index + 1]);
    }

    int num_remaining = num_samples % 2;

    if (num_remaining)
        audio_out[num_full] = audio_in[num_samples - 1];

    return num_full + num_remaining;
}

FORCE_INLINE void expandAudio(poly_float* audio_out, const poly_float* audio_in, int num_samples) {
    int num_full = num_samples / 2;
    if (num_samples % 2)
        audio_out[num_samples - 1] = audio_in[num_full];

    for (int i = num_full - 1; i >= 0; --i) {
        int out_index = 2 * i;
        audio_out[out_index] = audio_in[i];
        audio_out[out_index + 1] = swapVoices(audio_in[i]);
    }
}

} // namespace

poly_float Distortion::getDriveValue(int type, poly_float input_drive) {
    if (type == kBitCrush)
        return bitCrushScale(input_drive);
    if (type == kDownSample)
        return downSampleScale(input_drive);
    return driveDbScale(input_drive);
}

poly_float Distortion::getDrivenValue(int type, poly_float value, poly_float drive) {
    switch (type) {
        case kSoftClip:
            return softClip(value, drive);
        case kHardClip:
            return hardClip(value, drive);
        case kLinearFold:
            return linearFold(value, drive);
        case kSinFold:
            return sinFold(value, drive);
        case kBitCrush:
            return bitCrush(value, drive);
        case kDownSample:
            return bitCrush(value, poly_sub(poly_splat(1.001f), poly_div(poly_splat(kPeriodScale), drive)));
        default:
            return value;
    }
}

Distortion::Distortion() : Processor() {}

template <poly_float(*distort)(poly_float, poly_float), poly_float(*scale)(poly_float)>
void Distortion::processTimeInvariant(int num_samples, const poly_float* audio_in, const poly_float* drive,
                                      poly_float* audio_out) {
    for (int i = 0; i < num_samples; ++i) {
        poly_float current_drive = scale(drive[i]);
        poly_float sample = audio_in[i];
        audio_out[i] = distort(sample, current_drive);
        VITAL_ASSERT(isContained(audio_out[i]));
    }
}

void Distortion::processDownSample(int num_samples, const poly_float* audio_in, const poly_float* drive,
                                   poly_float* audio_out) {
    float sample_rate = sample_rate_;
    poly_float current_samples = current_samples_;

    for (int i = 0; i < num_samples; ++i) {
        poly_float current_period = poly_mul(downSampleScale(drive[i]), poly_splat(sample_rate));
        current_samples = poly_add(current_samples, poly_splat(1.0f));

        poly_float current_sample = audio_in[i];
        poly_float current_downsample = poly_bitwise_and(current_sample, kFirstMask);
        current_downsample = poly_add(current_downsample, swapVoices(current_downsample));

        poly_float update = poly_ge(current_samples, current_period);
        last_distorted_value_ = futils::maskLoad(last_distorted_value_, current_downsample, update);
        current_samples = futils::maskLoad(current_samples, poly_sub(current_samples, current_period), update);
        audio_out[i] = last_distorted_value_;
    }

    current_samples_ = current_samples;
}

void Distortion::process(int num_samples) {
    VITAL_ASSERT(input(0).source != nullptr);

    int type = static_cast<int>(poly_get_lane(input(kType).source->data()[0], 0));
    const poly_float* audio_in = input(kAudio).source->data();
    poly_float* audio_out = output(kAudioOut).data();
    const poly_float* drive_in = input(kDrive).source->data();
    poly_float* drive_out = output(kDriveOut).data();

    int compact_samples = compactAudio(audio_out, audio_in, num_samples);
    compactAudio(drive_out, drive_in, num_samples);

    if (type != type_) {
        type_ = type;
        last_distorted_value_ = poly_zero();
        current_samples_ = poly_zero();
    }

    switch (type) {
        case kSoftClip:
            processTimeInvariant<softClip, driveDbScale>(compact_samples, audio_out, drive_out, audio_out);
            break;
        case kHardClip:
            processTimeInvariant<hardClip, driveDbScale>(compact_samples, audio_out, drive_out, audio_out);
            break;
        case kLinearFold:
            processTimeInvariant<linearFold, driveDbScale>(compact_samples, audio_out, drive_out, audio_out);
            break;
        case kSinFold:
            processTimeInvariant<sinFold, driveDbScale>(compact_samples, audio_out, drive_out, audio_out);
            break;
        case kBitCrush:
            processTimeInvariant<bitCrush, bitCrushScale>(compact_samples, audio_out, drive_out, audio_out);
            break;
        case kDownSample:
            processDownSample(compact_samples, audio_out, drive_out, audio_out);
            break;
        default:
            copyBuffer(audio_out, audio_in, num_samples);
            return;
    }

    expandAudio(audio_out, audio_out, num_samples);
}

} // namespace spectral