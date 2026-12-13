#include "spectral/delay_module.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

void DelayModule::initDelays(float sample_rate) {
    int max_delay = static_cast<int>(4.0f * sample_rate);
    delay_l.buffer.assign(max_delay, 0.0f);
    delay_r.buffer.assign(max_delay, 0.0f);
    delay_l.max_delay = max_delay;
    delay_r.max_delay = max_delay;
}

void DelayModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    if (!initialized) {
        initDelays(sample_rate);
        initialized = true;
    }

    float actual_delay = delay_time;
    if (tempo_sync) {
        float beat_time = 60.0f / bpm;
        static const float divisions[17] = {
            4.0f, 3.0f, 2.0f, 1.5f, 1.333f, 1.0f, 0.75f, 0.666f,
            0.5f, 0.375f, 0.333f, 0.25f, 0.1875f, 0.166f, 0.125f, 0.09375f, 0.0625f
        };
        actual_delay = beat_time * divisions[tempo_div];
    }

    int delay_samples = static_cast<int>(actual_delay * sample_rate);
    delay_samples = clamp(delay_samples, 1, delay_l.max_delay - 1);

    // Simple low/high cut using one-pole filters
    float lp_coeff = std::exp(-2.0f * 3.14159265f * low_cut / sample_rate);
    float hp_coeff = std::exp(-2.0f * 3.14159265f * high_cut / sample_rate);

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];

        float in_l = x[0], in_r = x[1];

        // Read delayed
        int read_pos_l = delay_l.write_pos - delay_samples;
        if (read_pos_l < 0) read_pos_l += delay_l.max_delay;
        int read_pos_r = delay_r.write_pos - delay_samples;
        if (read_pos_r < 0) read_pos_r += delay_r.max_delay;

        float delayed_l = delay_l.buffer[read_pos_l];
        float delayed_r = delay_r.buffer[read_pos_r];

        // Apply feedback with filtering
        float fb_l = delayed_l * feedback;
        float fb_r = delayed_r * feedback;

        // Low cut (highpass)
        fb_l = fb_l - lp_coeff * (fb_l - delay_l.buffer[read_pos_l]);
        fb_r = fb_r - lp_coeff * (fb_r - delay_r.buffer[read_pos_r]);

        // High cut (lowpass)
        fb_l = hp_coeff * fb_l + (1.0f - hp_coeff) * delay_l.buffer[read_pos_l];
        fb_r = hp_coeff * fb_r + (1.0f - hp_coeff) * delay_r.buffer[read_pos_r];

        // Write new samples with feedback
        float write_l, write_r;
        switch (style) {
            case 1: // Ping-pong
                write_l = in_l + fb_r;
                write_r = in_r + fb_l;
                break;
            case 2: // Stereo
                write_l = in_l + fb_l;
                write_r = in_r + fb_r;
                break;
            case 3: // Reverse (simplified)
                write_l = in_l - fb_l;
                write_r = in_r - fb_r;
                break;
            default: // Normal
                write_l = in_l + fb_l;
                write_r = in_r + fb_r;
                break;
        }

        delay_l.buffer[delay_l.write_pos] = write_l;
        delay_r.buffer[delay_r.write_pos] = write_r;

        delay_l.write_pos = (delay_l.write_pos + 1) % delay_l.max_delay;
        delay_r.write_pos = (delay_r.write_pos + 1) % delay_r.max_delay;

        // Output mix
        float out_l = in_l * (1.0f - mix) + delayed_l * mix;
        float out_r = in_r * (1.0f - mix) + delayed_r * mix;

        output[f] = _mm_set_ps(out_r, out_r, out_l, out_l);
    }
}

} // namespace spectral