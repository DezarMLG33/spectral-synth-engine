#include "spectral/sallen_key_filter.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

SallenKeyFilter::SallenKeyFilter() { reset(); }

void SallenKeyFilter::reset() {
    for (int l = 0; l < 4; ++l) {
        for (int i = 0; i < 4; ++i) {
            state[l].z1[i] = 0.0f;
            state[l].z2[i] = 0.0f;
        }
    }
}

void SallenKeyFilter::updateCoefficients(float norm_freq, float res) {
    float w = 2.0f * 3.14159265f * norm_freq;
    float wc = std::tan(w * 0.5f);
    float q = 0.5f + res * 2.0f + drive * kDriveResonanceBoost;
    q = clamp(q, 0.5f, 10.0f);
    g = wc / (1.0f + wc / q + wc * wc);
    k = 2.0f * (1.0f - g / q);
}

void SallenKeyFilter::process(const poly_float* input, poly_float* output, int num_frames,
                              float midi_note, float cutoff_mod, float resonance_mod) {
    float norm_freq = computeNormalizedFreq(midi_note, cutoff_mod);
    float res = mapResonance(resonance + resonance_mod);
    updateCoefficients(norm_freq, res);

    poly_float drive_v = poly_splat(drive);

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        x = poly_mul(x, drive_v);

        float out_lanes[4];

        for (int lane = 0; lane < 4; ++lane) {
            float x_lane = x[lane];
            float z1 = state[lane].z1[lane];
            float z2 = state[lane].z2[lane];

            float g2 = g * g;
            float y = g2 * x_lane + k * z1 - z2;

            state[lane].z2[lane] = state[lane].z1[lane];
            state[lane].z1[lane] = y;

            out_lanes[lane] = y;
        }

        poly_float y = _mm_set_ps(out_lanes[3], out_lanes[2], out_lanes[1], out_lanes[0]);

        poly_float dry = input[f];
        if (blend <= 1.0f) {
            y = poly_add(poly_mul(poly_splat(1.0f - blend), dry), poly_mul(poly_splat(blend), y));
        } else {
            float t = blend - 1.0f;
            poly_float inv = poly_mul(poly_splat(-1.0f), y);
            y = poly_add(poly_mul(poly_splat(1.0f - t), y), poly_mul(poly_splat(t), inv));
        }

        output[f] = y;
    }
}

} // namespace spectral