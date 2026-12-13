#include "spectral/smooth_volume.h"
#include "spectral/common.h"

namespace spectral {

void SmoothVolume::process(poly_float* io, int num_frames) {
    if (std::abs(current_gain - target_gain) < 0.0001f) {
        current_gain = target_gain;
        poly_float g = poly_splat(current_gain);
        for (int f = 0; f < num_frames; ++f) io[f] = poly_mul(io[f], g);
        return;
    }

    for (int f = 0; f < num_frames; ++f) {
        current_gain += (target_gain - current_gain) * 0.001f;
        io[f] = poly_mul(io[f], poly_splat(current_gain));
    }
}

} // namespace spectral