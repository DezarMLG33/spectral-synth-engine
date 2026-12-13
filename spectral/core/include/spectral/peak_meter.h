#pragma once

#include "spectral/poly_values.h"

namespace spectral {

class PeakMeter {
public:
    PeakMeter() = default;

    void process(poly_float* io, int num_frames);

    float getPeak() const { return peak; }
    void resetPeak() { peak = 0.0f; }

private:
    float peak = 0.0f;
};

} // namespace spectral