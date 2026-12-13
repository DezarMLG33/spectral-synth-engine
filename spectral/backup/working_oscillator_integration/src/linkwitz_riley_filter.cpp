#include "spectral/linkwitz_riley_filter.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

LinkwitzRileyFilter::LinkwitzRileyFilter() { reset(); }

void LinkwitzRileyFilter::reset() {
    for (int i = 0; i < 2; ++i) {
        for (int l = 0; l < 4; ++l) {
            low_stages[i].z[l] = poly_zero();
            high_stages[i].z[l] = poly_zero();
        }
    }
}

void LinkwitzRileyFilter::updateCoefficients(float freq) {
    float w = 2.0f * 3.14159265f * freq / sample_rate;
    float wc = std::tan(w * 0.5f);
    float wc2 = wc * wc;

    int num_stages = lr_order / 2;
    float q = 0.541196f; // Butterworth Q for LR

    for (int i = 0; i < num_stages; ++i) {
        float k = wc;
        if (lr_order == 4) {
            // 4th order LR = two 2nd order Butterworth
            float theta = 3.14159265f * (2 * i + 1) / (2 * lr_order);
            k = wc / std::cos(theta);
        }

        float k2 = k * k;
        float norm = 1.0f / (1.0f + k / q + k2);

        // Lowpass coefficients
        low_stages[i].b[0] = k2 * norm;
        low_stages[i].b[1] = 2.0f * k2 * norm;
        low_stages[i].b[2] = k2 * norm;
        low_stages[i].a[0] = 1.0f;
        low_stages[i].a[1] = 2.0f * (k2 - 1.0f) * norm;
        low_stages[i].a[2] = (1.0f - k / q + k2) * norm;

        // Highpass coefficients
        high_stages[i].b[0] = 1.0f * norm;
        high_stages[i].b[1] = -2.0f * norm;
        high_stages[i].b[2] = 1.0f * norm;
        high_stages[i].a[0] = 1.0f;
        high_stages[i].a[1] = 2.0f * (k2 - 1.0f) * norm;
        high_stages[i].a[2] = (1.0f - k / q + k2) * norm;
    }
}

void LinkwitzRileyFilter::process(const poly_float* input, poly_float* output, int num_frames,
                                  float midi_note, float cutoff_mod, float resonance_mod) {
    float freq = computeCutoffHz(midi_note, cutoff_mod);
    updateCoefficients(freq);

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        poly_float low = x, high = x;

        int num_stages = lr_order / 2;

        for (int i = 0; i < num_stages; ++i) {
            // Process lowpass
            for (int l = 0; l < 4; ++l) {
                poly_float in_l;
                switch (l) {
                    case 0: in_l = _mm_shuffle_ps(low, low, _MM_SHUFFLE(0, 0, 0, 0)); break;
                    case 1: in_l = _mm_shuffle_ps(low, low, _MM_SHUFFLE(1, 1, 1, 1)); break;
                    case 2: in_l = _mm_shuffle_ps(low, low, _MM_SHUFFLE(2, 2, 2, 2)); break;
                    case 3: in_l = _mm_shuffle_ps(low, low, _MM_SHUFFLE(3, 3, 3, 3)); break;
                }
                poly_float z1 = low_stages[i].z[l];
                poly_float z2 = (l < 3) ? low_stages[i].z[l+1] : poly_zero();

                poly_float b0 = poly_splat(low_stages[i].b[0]);
                poly_float b1 = poly_splat(low_stages[i].b[1]);
                poly_float b2 = poly_splat(low_stages[i].b[2]);
                poly_float a1 = poly_splat(low_stages[i].a[1]);
                poly_float a2 = poly_splat(low_stages[i].a[2]);

                poly_float out = poly_add(poly_mul(b0, in_l),
                                poly_sub(poly_mul(b1, z1), poly_mul(b2, z2)));
                out = poly_sub(out, poly_add(poly_mul(a1, z1), poly_mul(a2, z2)));

                low_stages[i].z[l] = out;
                switch (l) {
                    case 0: low = _mm_insert_ps(low, out, 0); break;
                    case 1: low = _mm_insert_ps(low, out, 1); break;
                    case 2: low = _mm_insert_ps(low, out, 2); break;
                    case 3: low = _mm_insert_ps(low, out, 3); break;
                }
            }

            // Process highpass
            for (int l = 0; l < 4; ++l) {
                poly_float in_l;
                switch (l) {
                    case 0: in_l = _mm_shuffle_ps(high, high, _MM_SHUFFLE(0, 0, 0, 0)); break;
                    case 1: in_l = _mm_shuffle_ps(high, high, _MM_SHUFFLE(1, 1, 1, 1)); break;
                    case 2: in_l = _mm_shuffle_ps(high, high, _MM_SHUFFLE(2, 2, 2, 2)); break;
                    case 3: in_l = _mm_shuffle_ps(high, high, _MM_SHUFFLE(3, 3, 3, 3)); break;
                }
                poly_float z1 = high_stages[i].z[l];
                poly_float z2 = (l < 3) ? high_stages[i].z[l+1] : poly_zero();

                poly_float b0 = poly_splat(high_stages[i].b[0]);
                poly_float b1 = poly_splat(high_stages[i].b[1]);
                poly_float b2 = poly_splat(high_stages[i].b[2]);
                poly_float a1 = poly_splat(high_stages[i].a[1]);
                poly_float a2 = poly_splat(high_stages[i].a[2]);

                poly_float out = poly_add(poly_mul(b0, in_l),
                                poly_sub(poly_mul(b1, z1), poly_mul(b2, z2)));
                out = poly_sub(out, poly_add(poly_mul(a1, z1), poly_mul(a2, z2)));

                high_stages[i].z[l] = out;
                switch (l) {
                    case 0: high = _mm_insert_ps(high, out, 0); break;
                    case 1: high = _mm_insert_ps(high, out, 1); break;
                    case 2: high = _mm_insert_ps(high, out, 2); break;
                    case 3: high = _mm_insert_ps(high, out, 3); break;
                }
            }
        }

        output[f] = poly_add(low, high); // Sum for flat response
    }
}

void LinkwitzRileyFilter::getOutputs(poly_float* low_out, poly_float* high_out, int num_frames) {
    // Would need to store intermediate results
    // Simplified - just copy input
    for (int f = 0; f < num_frames; ++f) {
        low_out[f] = poly_zero();
        high_out[f] = poly_zero();
    }
}

} // namespace spectral