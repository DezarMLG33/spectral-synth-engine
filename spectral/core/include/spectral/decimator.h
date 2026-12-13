#pragma once

#include "spectral/poly_values.h"
#include "spectral/iir_halfband_decimator.h"

namespace spectral {

class Decimator {
public:
    Decimator() = default;
    ~Decimator() = default;

    void setOversample(int amt);
    void process(const poly_float* input, poly_float* output, int num_frames);

private:
    int oversample = 1;
    IirHalfbandDecimator stages[3];
    aligned_unique_ptr<poly_float[]> temp_buffer;
};

} // namespace spectral