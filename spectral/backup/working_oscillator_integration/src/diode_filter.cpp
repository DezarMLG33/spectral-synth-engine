#include "spectral/diode_filter.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

DiodeFilter::DiodeFilter() { reset(); }

void DiodeFilter::reset() {
    for (int s = 0; s < 4; ++s) for (int l = 0; l < 4; ++l) stages[s][l].reset();
    for (int l = 0; l < 4; ++l) hp[l].reset();
}

void DiodeFilter::updateCoefficients(float norm_freq, float res) {
    float w = 2.0f * 3.14159265f * norm_freq;
    g = std::tan(w * 0.5f);
    k = 4.0f * res * 0.5f;
    k = clamp(k, 0.0f, 3.9f);
}

void DiodeFilter::process(const poly_float* input, poly_float* output, int num_frames,
                          float midi_note, float cutoff_mod, float resonance_mod) {
    float norm_freq = computeNormalizedFreq(midi_note, cutoff_mod);
    float res = mapResonance(resonance + resonance_mod);
    updateCoefficients(norm_freq, res);

    poly_float g_v = poly_splat(g);
    poly_float k_v = poly_splat(k);
    poly_float drive_v = poly_splat(drive);

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        x = poly_mul(x, drive_v);

        // Process HP stage for each lane
        for (int lane = 0; lane < 4; ++lane) {
            poly_float x_lane;
            switch (lane) {
                case 0: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(0, 0, 0, 0)); break;
                case 1: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(1, 1, 1, 1)); break;
                case 2: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(2, 2, 2, 2)); break;
                case 3: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(3, 3, 3, 3)); break;
            }
            x_lane = hp[lane].processHP(x_lane, lane);
            switch (lane) {
                case 0: x = _mm_insert_ps(x, x_lane, 0); break;
                case 1: x = _mm_insert_ps(x, x_lane, 1); break;
                case 2: x = _mm_insert_ps(x, x_lane, 2); break;
                case 3: x = _mm_insert_ps(x, x_lane, 3); break;
            }
        }

        for (int s = 0; s < 4; ++s) {
            for (int lane = 0; lane < 4; ++lane) {
                poly_float x_lane;
                switch (lane) {
                    case 0: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(0, 0, 0, 0)); break;
                    case 1: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(1, 1, 1, 1)); break;
                    case 2: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(2, 2, 2, 2)); break;
                    case 3: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(3, 3, 3, 3)); break;
                }
                poly_float state = stages[s][lane].state[lane];

                poly_float diff = poly_sub(x_lane, state);
                poly_float exp_diff = poly_splat(1.0f);
                poly_float x2 = poly_mul(diff, diff);
                poly_float exp_approx = poly_add(poly_add(poly_splat(1.0f), diff), poly_mul(poly_splat(0.5f), x2));

                poly_float y = poly_add(state, poly_mul(g_v, poly_sub(exp_approx, poly_splat(1.0f))));
                stages[s][lane].state[lane] = y;
                switch (lane) {
                    case 0: x = _mm_insert_ps(x, y, 0); break;
                    case 1: x = _mm_insert_ps(x, y, 1); break;
                    case 2: x = _mm_insert_ps(x, y, 2); break;
                    case 3: x = _mm_insert_ps(x, y, 3); break;
                }
            }
        }

        poly_float out = poly_sub(x, poly_mul(k_v, x));

        poly_float dry = input[f];
        if (blend <= 1.0f) {
            out = poly_add(poly_mul(poly_splat(1.0f - blend), dry), poly_mul(poly_splat(blend), out));
        } else {
            float t = blend - 1.0f;
            poly_float inv = poly_mul(poly_splat(-1.0f), out);
            out = poly_add(poly_mul(poly_splat(1.0f - t), out), poly_mul(poly_splat(t), inv));
        }

        output[f] = out;
    }
}

} // namespace spectral