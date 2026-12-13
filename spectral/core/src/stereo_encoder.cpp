#include "spectral/stereo_encoder.h"
#include "spectral/common.h"

namespace spectral {

void StereoEncoder::process(poly_float* io, int num_frames) {
    for (int f = 0; f < num_frames; ++f) {
        poly_float x = io[f];
        float l1 = x[0], r1 = x[1], l2 = x[2], r2 = x[3];

        float out_l1, out_r1, out_l2, out_r2;

        if (mode == kSpread) {
            float mid1 = (l1 + r1) * 0.5f;
            float side1 = (l1 - r1) * 0.5f * width;
            out_l1 = mid1 + side1;
            out_r1 = mid1 - side1;

            float mid2 = (l2 + r2) * 0.5f;
            float side2 = (l2 - r2) * 0.5f * width;
            out_l2 = mid2 + side2;
            out_r2 = mid2 - side2;
        } else {
            float angle = width * 1.5708f;
            float c = std::cos(angle), s = std::sin(angle);
            out_l1 = l1 * c - r1 * s;
            out_r1 = l1 * s + r1 * c;
            out_l2 = l2 * c - r2 * s;
            out_r2 = l2 * s + r2 * c;
        }

        io[f] = _mm_set_ps(out_r2, out_l2, out_r1, out_l1);
    }
}

} // namespace spectral