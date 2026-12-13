#pragma once

#include "spectral/poly_values.h"
#include "spectral/value.h"

namespace spectral {

class SmoothVolume {
public:
    SmoothVolume() = default;

    void setVolumeDb(float db) {
        volume_db = clamp(db, -80.0f, 0.0f);
        target_gain = std::pow(10.0f, volume_db * 0.05f);
    }

    void process(poly_float* io, int num_frames);

private:
    float volume_db = 0.0f;
    float target_gain = 1.0f;
    float current_gain = 1.0f;
};

} // namespace spectral