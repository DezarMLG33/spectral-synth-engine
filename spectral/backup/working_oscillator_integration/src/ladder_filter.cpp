#include "spectral/ladder_filter.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

LadderFilter::LadderFilter() {
    reset();
}

void LadderFilter::reset() {
    for (int s = 0; s < kNumStages; ++s) {
        for (int lane = 0; lane < 4; ++lane) {
            stages[s][lane].reset();
        }
    }
}

void LadderFilter::updateCoefficients(float norm_freq, float res) {
    float w = 2.0f * 3.14159265f * norm_freq;
    g = std::tan(w * 0.5f);
    k = 4.0f * res * kResonanceTuning;
    k = clamp(k, 0.0f, 3.99f);
}

void LadderFilter::process(const poly_float* input, poly_float* output, int num_frames,
                           float midi_note, float cutoff_mod, float resonance_mod) {
    float norm_freq = computeNormalizedFreq(midi_note, cutoff_mod);
    float res = mapResonance(resonance + resonance_mod);
    updateCoefficients(norm_freq, res);

    poly_float g_v = poly_splat(g);
    poly_float k_v = poly_splat(k);
    poly_float drive_v = poly_splat(drive);
    poly_float blend_v = poly_splat(blend);

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        x = poly_mul(x, drive_v);

        for (int s = 0; s < kNumStages; ++s) {
            for (int lane = 0; lane < 4; ++lane) {
                // Use switch to make shuffle constant compile-time
                poly_float x_lane;
                switch (lane) {
                    case 0: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(0, 0, 0, 0)); break;
                    case 1: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(1, 1, 1, 1)); break;
                    case 2: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(2, 2, 2, 2)); break;
                    case 3: x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(3, 3, 3, 3)); break;
                }

                poly_float state = stages[s][lane].state[lane];
                poly_float diff = poly_sub(x_lane, state);

                poly_float abs_diff = _mm_and_ps(diff, _mm_set1_ps(0x7fffffff));
                poly_float one = poly_splat(1.0f);
                poly_float sat = poly_div(diff, poly_add(one, abs_diff));

                poly_float y = poly_add(state, poly_mul(g_v, sat));
                stages[s][lane].state[lane] = y;
                x = y;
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