#include "spectral/envelope.h"
#include "spectral/common.h"
#include <cmath>
#include <climits>

namespace spectral {

Envelope::Envelope() { reset(); }

void Envelope::reset() {
    segment = kDelay;
    value = 0.0f;
    target = 0.0f;
    rate = 0.0f;
    samples_remaining = 0;
    velocity = 1.0f;
}

float Envelope::timeToRate(float time_sec, float power_curve) {
    if (time_sec <= 0.0f) return 1.0f;
    float max_time = 2.37842f;
    float normalized = time_sec / max_time;
    float param = std::pow(normalized, 0.25f);

    if (power_curve != 0.0f) {
        float sign = (param >= 0) ? 1.0f : -1.0f;
        param = sign * std::pow(std::abs(param), 1.0f + power_curve * 0.1f);
    }

    return 1.0f / (param * sample_rate * max_time + 1.0f);
}

void Envelope::noteOn(float vel) {
    velocity = vel;
    segment = kDelay;
    value = 0.0f;

    if (delay > 0.0f) {
        target = 0.0f;
        rate = timeToRate(delay, 0.0f);
        power = 1.0f;
        samples_remaining = static_cast<int>(delay * sample_rate);
    } else {
        segment = kAttack;
        target = 1.0f * velocity;
        rate = timeToRate(attack, attack_power);
        power = (attack_power >= 0) ? (1.0f + attack_power * 0.1f) : (1.0f / (1.0f - attack_power * 0.1f));
        samples_remaining = static_cast<int>(attack * sample_rate);
    }
}

void Envelope::noteOff() {
    segment = kRelease;
    target = 0.0f;
    rate = timeToRate(release, release_power);
    power = (release_power >= 0) ? (1.0f + release_power * 0.1f) : (1.0f / (1.0f - release_power * 0.1f));
    samples_remaining = static_cast<int>(release * sample_rate);
}

float Envelope::process() {
    if (samples_remaining <= 0) {
        switch (segment) {
            case kDelay:
                segment = kAttack;
                target = 1.0f * velocity;
                rate = timeToRate(attack, attack_power);
                power = (attack_power >= 0) ? (1.0f + attack_power * 0.1f) : (1.0f / (1.0f - attack_power * 0.1f));
                samples_remaining = static_cast<int>(attack * sample_rate);
                break;
            case kAttack:
                segment = kHold;
                target = 1.0f * velocity;
                rate = 0.0f;
                samples_remaining = static_cast<int>(hold * sample_rate);
                break;
            case kHold:
                segment = kDecay;
                target = sustain;
                rate = timeToRate(decay, decay_power);
                power = (decay_power >= 0) ? (1.0f + decay_power * 0.1f) : (1.0f / (1.0f - decay_power * 0.1f));
                samples_remaining = static_cast<int>(decay * sample_rate);
                break;
            case kDecay:
                segment = kSustain;
                target = sustain;
                rate = 0.0f;
                samples_remaining = INT_MAX;
                break;
            case kSustain:
                rate = 0.0f;
                samples_remaining = INT_MAX;
                break;
            case kRelease:
                segment = kDelay;
                rate = 0.0f;
                samples_remaining = 0;
                break;
        }
    }

    if (rate > 0.0f) {
        float diff = target - value;
        if (power != 1.0f) {
            diff = std::copysign(std::pow(std::abs(diff), power), diff);
        }
        value += diff * rate;
        value = clamp(value, 0.0f, 1.0f);
    }

    samples_remaining--;
    return value;
}

void Envelope::processAudio(poly_float* output, int num_frames) {
    for (int f = 0; f < num_frames; ++f) {
        float v = process();
        output[f] = poly_splat(v);
    }
}

} // namespace spectral