#include "spectral/chorus.h"
#include "spectral/poly_values.h"
#include "spectral/futils.h"
#include "spectral/synth_constants.h"
#include <cmath>

namespace spectral {

// Fast sine approximation for scalar (for LFO)
static inline float fast_sin(float x) {
    // x in [0, 1) representing phase
    // Map to [-pi, pi] and use polynomial approximation
    x = x * 2.0f * 3.14159265358979f - 3.14159265358979f;
    float x2 = x * x;
    float x3 = x2 * x;
    float x5 = x3 * x2;
    float x7 = x5 * x2;
    return x - x3 / 6.0f + x5 / 120.0f - x7 / 5040.0f;
}

// Equal power crossfade
static inline float equal_power_fade(float t) {
    // t in [0, 1], returns sin(t * pi/2)
    return fast_sin(t * 0.5f);
}

static inline float equal_power_fade_inverse(float t) {
    // t in [0, 1], returns cos(t * pi/2)
    return fast_sin((1.0f - t) * 0.5f);
}

void Chorus::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    float sample_rate = sample_rate_;

    // LFO frequency (from tempo sync or free-running rate)
    float lfo_freq = getDelayTimeHz();

    // Update LFO phase (scalar, then splat)
    float phase_inc = lfo_freq / sample_rate;
    float phase_scalar = phase_[0];
    phase_scalar = fmodf(phase_scalar + phase_inc, 1.0f);
    phase_ = poly_splat(phase_scalar);

    // Voice management
    int num_voices = voices_;
    if (num_voices > kMaxVoices) num_voices = kMaxVoices;

    for (int i = last_num_voices_; i < num_voices; ++i) {
        delays_[i]->hardReset();
        feedback_filters_[i].reset();
    }
    last_num_voices_ = num_voices;

    // Get delay times
    float delay1 = delay1_;
    float delay2 = delay2_;
    float avg_delay = (delay1 + delay2) * 0.5f;

    // Modulation depth
    float mod_depth = depth_ * kMaxModulation;

    // Process each delay line (voice)
    for (int v = 0; v < num_voices; ++v) {
        // Phase offset per voice
        float pair_offset = v * 0.25f / num_voices;
        float phase_offset = pair_offset + 0.5f / num_voices;
        float voice_phase_scalar = phase_scalar + phase_offset;
        voice_phase_scalar = fmodf(voice_phase_scalar, 1.0f);

        // LFO modulation (sine wave) - scalar
        float mod = fast_sin(voice_phase_scalar) * 0.5f + 0.5f;

        // Delay time for this voice
        float delay_t = v > 0 ? v / (num_voices - 1.0f) : 0.0f;
        float delay = mod * mod_depth + futils::interpolate(delay1, avg_delay, delay_t);

        // Convert to frequency for delay line
        float delay_frequency = 1.0f / futils::max(0.00001f, delay);
        delay_frequencies_[v] = delay_frequency;

        // Process delay line
        // Read
        float delay_samples = sample_rate / delay_frequency;
        poly_float read_val = delays_[v]->get(poly_splat(delay_samples));

        // Feedback filter
        poly_float fb = feedback_filters_[v].tickBasic(read_val);

        // Write
        poly_float write_val = poly_add(read_val, poly_mul(fb, poly_splat(feedback_)));
        delays_[v]->push(write_val);
    }

    // Equal power crossfade for wet/dry based on depth
    float wet_value = 1.0f - std::exp(-depth_ * 4.0f);
    wet_value = futils::clamp(wet_value, 0.0f, 1.0f);
    float target_wet_scalar = equal_power_fade(wet_value);
    float target_dry_scalar = equal_power_fade_inverse(wet_value);

    poly_float target_wet = poly_splat(target_wet_scalar);
    poly_float target_dry = poly_splat(target_dry_scalar);

    // Smooth crossfade
    poly_float tick_inc = poly_splat(1.0f / num_frames);
    poly_float delta_wet = poly_mul(poly_sub(target_wet, wet_), tick_inc);
    poly_float delta_dry = poly_mul(poly_sub(target_dry, dry_), tick_inc);

    poly_float current_wet = wet_;
    poly_float current_dry = dry_;

    // Mix output
    for (int i = 0; i < num_frames; ++i) {
        // Sum all delay outputs
        poly_float sum = poly_zero();
        for (int v = 0; v < num_voices; ++v) {
            float delay_samples = sample_rate / delay_frequencies_[v];
            poly_float read_val = delays_[v]->get(poly_splat(delay_samples));
            sum = poly_add(sum, poly_mul(read_val, poly_splat(0.5f)));
        }

        // Apply crossfade
        current_wet = poly_add(current_wet, delta_wet);
        current_dry = poly_add(current_dry, delta_dry);

        output[i] = poly_add(poly_mul(current_dry, input[i]), poly_mul(current_wet, sum));
    }

    wet_ = current_wet;
    dry_ = current_dry;
}

} // namespace spectral