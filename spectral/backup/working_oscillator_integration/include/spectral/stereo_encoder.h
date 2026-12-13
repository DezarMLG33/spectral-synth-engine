#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"

namespace spectral {

class StereoEncoder {
public:
    enum Mode { kSpread = 0, kRotate = 1, kNumStereoModes };

    StereoEncoder() = default;

    void setMode(Mode m) { mode = m; }
    void setWidth(float w) { width = clamp(w, 0.0f, 1.0f); }

    void process(poly_float* io, int num_frames);

private:
    Mode mode = kSpread;
    float width = 1.0f;
};

} // namespace spectral