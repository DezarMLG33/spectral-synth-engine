#include "spectral/reverb_module.h"
#include "spectral/common.h"
#include <cmath>
#include <random>

namespace spectral {

void ReverbModule::initFDN(float sample_rate) {
    // Prime delay lengths for 8 delay lines (in samples)
    static const int prime_delays[8] = {1433, 1601, 1871, 2053, 2239, 2417, 2591, 2777};

    // Scale by decay time and sample rate
    float scale = decay_time * sample_rate / 3000.0f;

    for (int i = 0; i < 8; ++i) {
        int delay = static_cast<int>(prime_delays[i] * scale);
        delay = clamp(delay, 100, static_cast<int>(4.0f * sample_rate));
        delay_lines[i].buffer = std::make_unique<poly_float[]>(delay);
        for (int j = 0; j < delay; ++j) {
            delay_lines[i].buffer[j] = poly_zero();
        }
        delay_lines[i].delay_samples = delay;
        delay_lines[i].write_pos = 0;

        // Modulation
        mod_phase_inc[i] = 2.0f * 3.14159265f * (0.1f + i * 0.05f) * mod_rate / sample_rate;
    }

    // Householder feedback matrix (orthogonal, unitary)
    float n = 8.0f;
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            feedback_matrix[i][j] = (i == j) ? (2.0f / n - 1.0f) : (2.0f / n);
        }
    }

    // LP/HP filter coefficients
    for (int i = 0; i < 8; ++i) {
        lp_state[i] = 0.0f;
        hp_state[i] = 0.0f;
    }
}

void ReverbModule::updateMatrix(float damping_val) {
    // Damping affects feedback matrix gain
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            feedback_matrix[i][j] *= (1.0f - damping_val * 0.5f);
        }
    }
}

void ReverbModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    if (!initialized) {
        initFDN(sample_rate);
        initialized = true;
    }

    updateMatrix(damping);

    float lp_coeff = std::exp(-2.0f * 3.14159265f * low_cut / sample_rate);
    float hp_coeff = std::exp(-2.0f * 3.14159265f * high_cut / sample_rate);

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        float in_l = x[0], in_r = x[1];

        // Input to delay lines
        float inputs[8];
        inputs[0] = in_l; inputs[1] = in_r;
        for (int i = 2; i < 8; ++i) inputs[i] = 0.0f;

        // Read delay lines and apply feedback matrix
        float outputs[8] = {0};
        for (int i = 0; i < 8; ++i) {
            DelayLine& dl = delay_lines[i];
            int read_pos = dl.write_pos;
            if (read_pos < 0) read_pos += dl.delay_samples;

            float delayed = dl.buffer[read_pos][0]; // Left channel

            // Apply LP/HP filtering
            lp_state[i] = lp_coeff * lp_state[i] + (1.0f - lp_coeff) * delayed;
            hp_state[i] = hp_coeff * (hp_state[i] + delayed - lp_state[i]);
            delayed = hp_state[i];

            // Modulation
            float mod = std::sin(mod_phase[i]) * mod_depth * 0.001f * sample_rate;
            mod_phase[i] += mod_phase_inc[i];
            if (mod_phase[i] > 2.0f * 3.14159265f) mod_phase[i] -= 2.0f * 3.14159265f;

            float mod_delayed = delayed; // Simplified - no fractional delay

            // Write input + feedback
            float fb = 0.0f;
            for (int j = 0; j < 8; ++j) {
                fb += feedback_matrix[i][j] * outputs[j];
            }

            float write_val = inputs[i] + fb;
            if (freeze) write_val = fb; // Freeze mode

            dl.buffer[dl.write_pos] = poly_splat(write_val);
            dl.write_pos = (dl.write_pos + 1) % dl.delay_samples;

            outputs[i] = mod_delayed;
        }

        // Mix to stereo output
        float out_l = outputs[0] + outputs[2] + outputs[4] + outputs[6];
        float out_r = outputs[1] + outputs[3] + outputs[5] + outputs[7];

        out_l *= 0.5f * width;
        out_r *= 0.5f * width;

        float dry_l = in_l * (1.0f - dry_wet);
        float dry_r = in_r * (1.0f - dry_wet);

        output[f] = _mm_set_ps(out_r + dry_r, out_r + dry_r, out_l + dry_l, out_l + dry_l);
    }
}

} // namespace spectral