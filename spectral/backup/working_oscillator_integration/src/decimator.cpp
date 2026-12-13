#include "spectral/decimator.h"
#include "spectral/iir_halfband_decimator.h"
#include "spectral/common.h"

namespace spectral {

void Decimator::setOversample(int amt) {
    oversample = amt;
    temp_buffer = make_aligned_unique<poly_float>(kMaxBufferSizeOS);
}

void Decimator::process(const poly_float* input, poly_float* output, int num_frames) {
    if (oversample <= 1) {
        for (int f = 0; f < num_frames; ++f) output[f] = input[f];
        return;
    }

    poly_float* current_in = const_cast<poly_float*>(input);
    poly_float* current_out = temp_buffer.get();

    int stages_needed = 0;
    int os = oversample;
    while (os > 1) { stages_needed++; os >>= 1; }

    int current_frames = num_frames * oversample;
    for (int s = 0; s < stages_needed; ++s) {
        stages[s].process(current_in, current_out, current_frames);
        current_frames /= 2;
        std::swap(current_in, current_out);
    }

    for (int f = 0; f < num_frames; ++f) output[f] = current_in[f];
}

} // namespace spectral