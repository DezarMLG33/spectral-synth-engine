#include "spectral/phaser_module.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

void PhaserModule::updateCoefficients(float sample_rate) {
    float base_freq = 200.0f + depth * 8000.0f;
    float w = 2.0f * 3.14159265f * base_freq / sample_rate;
    float g = std::tan(w * 0.5f);
    float a1 = (g - 1.0f) / (g + 1.0f);

    for (int s = 0; s < stages; ++s) {
        float spread_phase = spread * s * 3.14159265f;
        float stage_freq = base_freq * std::pow(2.0f, spread_phase / 12.0f);
        w = 2.0f * 3.14159265f * stage_freq / sample_rate;
        g = std::tan(w * 0.5f);
        float coeff = (g - 1.0f) / (g + 1.0f);

        for (int ch = 0; ch < (stereo ? 2 : 1); ++ch) {
            ap_stages[s][ch].coeff = coeff;
        }
    }
}

void PhaserModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    updateCoefficients(sample_rate);

    float lfo_inc = 2.0f * 3.14159265f * rate / sample_rate;

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        poly_float y = x;

        // Modulate allpass coefficients with LFO
        for (int s = 0; s < stages; ++s) {
            float mod = std::sin(lfo_phase + s * spread * 3.14159265f) * 0.5f;
            float mod_freq = 200.0f * std::pow(2.0f, mod * 10.0f);
            float w = 2.0f * 3.14159265f * mod_freq / sample_rate;
            float g = std::tan(w * 0.5f);
            float coeff = (g - 1.0f) / (g + 1.0f);

            for (int ch = 0; ch < (stereo ? 2 : 1); ++ch) {
                ap_stages[s][ch].coeff = coeff;
            }
        }

        lfo_phase += lfo_inc;
        if (lfo_phase > 2.0f * 3.14159265f) lfo_phase -= 2.0f * 3.14159265f;

        for (int ch = 0; ch < (stereo ? 2 : 1); ++ch) {
            poly_float x_ch;
            if (ch == 0) {
                x_ch = _mm_shuffle_ps(x, x, _MM_SHUFFLE(0, 0, 0, 0));
            } else {
                x_ch = _mm_shuffle_ps(x, x, _MM_SHUFFLE(1, 1, 1, 1));
            }
            poly_float y_ch = x_ch;

            for (int s = 0; s < stages; ++s) {
                float a = ap_stages[s][ch].coeff;
                poly_float a_v = poly_splat(a);
                poly_float z = ap_stages[s][ch].state[ch];

                poly_float out = poly_sub(poly_mul(poly_splat(-a), x_ch), z);
                z = poly_add(x_ch, poly_mul(a_v, out));
                ap_stages[s][ch].state[ch] = z;
                y_ch = out;
            }

            if (ch == 0) {
                y = _mm_insert_ps(y, y_ch, 0);
            } else {
                y = _mm_insert_ps(y, y_ch, 1);
            }
        }

        poly_float fb = poly_mul(poly_splat(feedback), y);
        output[f] = poly_add(poly_mul(poly_splat(1.0f - mix), x),
                             poly_mul(poly_splat(mix), poly_add(y, fb)));
    }
}

} // namespace spectral