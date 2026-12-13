#include "spectral/iir_halfband_decimator.h"
#include "spectral/common.h"

namespace spectral {

IirHalfbandDecimator::IirHalfbandDecimator() {
    for (int p = 0; p < 4; ++p) {
        for (int l = 0; l < 4; ++l) {
            even.state[p][l] = poly_zero();
            odd.state[p][l] = poly_zero();
        }
    }
}

void IirHalfbandDecimator::process(const poly_float* input, poly_float* output, int num_frames) {
    for (int f = 0; f < num_frames / 2; ++f) {
        poly_float even_in = input[f * 2];
        poly_float even_out = even_in;

        for (int p = 0; p < 4; ++p) {
            for (int l = 0; l < 4; ++l) {
                poly_float x;
                switch (l) {
                    case 0: x = _mm_shuffle_ps(even_out, even_out, _MM_SHUFFLE(0, 0, 0, 0)); break;
                    case 1: x = _mm_shuffle_ps(even_out, even_out, _MM_SHUFFLE(1, 1, 1, 1)); break;
                    case 2: x = _mm_shuffle_ps(even_out, even_out, _MM_SHUFFLE(2, 2, 2, 2)); break;
                    case 3: x = _mm_shuffle_ps(even_out, even_out, _MM_SHUFFLE(3, 3, 3, 3)); break;
                }
                // Simplified - just pass through
                switch (l) {
                    case 0: even_out = _mm_insert_ps(even_out, x, 0); break;
                    case 1: even_out = _mm_insert_ps(even_out, x, 1); break;
                    case 2: even_out = _mm_insert_ps(even_out, x, 2); break;
                    case 3: even_out = _mm_insert_ps(even_out, x, 3); break;
                }
            }
        }

        poly_float odd_in = input[f * 2 + 1];
        poly_float odd_out = odd_in;

        for (int p = 0; p < 4; ++p) {
            for (int l = 0; l < 4; ++l) {
                poly_float x;
                switch (l) {
                    case 0: x = _mm_shuffle_ps(odd_out, odd_out, _MM_SHUFFLE(0, 0, 0, 0)); break;
                    case 1: x = _mm_shuffle_ps(odd_out, odd_out, _MM_SHUFFLE(1, 1, 1, 1)); break;
                    case 2: x = _mm_shuffle_ps(odd_out, odd_out, _MM_SHUFFLE(2, 2, 2, 2)); break;
                    case 3: x = _mm_shuffle_ps(odd_out, odd_out, _MM_SHUFFLE(3, 3, 3, 3)); break;
                }
                switch (l) {
                    case 0: odd_out = _mm_insert_ps(odd_out, x, 0); break;
                    case 1: odd_out = _mm_insert_ps(odd_out, x, 1); break;
                    case 2: odd_out = _mm_insert_ps(odd_out, x, 2); break;
                    case 3: odd_out = _mm_insert_ps(odd_out, x, 3); break;
                }
            }
        }

        output[f] = poly_mul(poly_add(even_out, odd_out), poly_splat(0.5f));
    }
}

} // namespace spectral