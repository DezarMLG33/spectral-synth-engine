#include "spectral/peak_meter.h"
#include "spectral/common.h"

namespace spectral {

void PeakMeter::process(poly_float* io, int num_frames) {
    for (int f = 0; f < num_frames; ++f) {
        for (int lane = 0; lane < 4; ++lane) {
            float val = io[f][lane];
            peak = std::max(peak, std::abs(val));
            if (val > 1.0f) val = 1.0f;
            else if (val < -1.0f) val = -1.0f;
            io[f][lane] = val;
        }
    }
}

} // namespace spectral