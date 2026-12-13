#pragma once

#include "spectral/poly_values.h"
#include <array>

namespace spectral {

class IirHalfbandDecimator {
public:
    IirHalfbandDecimator();

    void process(const poly_float* input, poly_float* output, int num_frames);

private:
    struct Branch {
        poly_float state[4][4];
        float coeffs[4][5];
    } even, odd;

    static constexpr float kEvenCoeffs[4][5] = {
        { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
        { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
        { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
        { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f }
    };
    static constexpr float kOddCoeffs[4][5] = {
        { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
        { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
        { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
        { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f }
    };
};

} // namespace spectral