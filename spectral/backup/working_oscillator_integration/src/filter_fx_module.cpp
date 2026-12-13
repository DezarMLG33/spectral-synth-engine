#include "spectral/filter_fx_module.h"
#include "spectral/common.h"

namespace spectral {

void FilterFXModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    // FilterFX is a filter that can be modulated by envelope and LFO
    // For now, just process as a regular filter
    filter.process(input, output, num_frames, 69.0f, 0.0f, 0.0f);

    // Apply dry/wet mix
    for (int f = 0; f < num_frames; ++f) {
        output[f] = poly_add(poly_mul(poly_splat(1.0f - mix), input[f]),
                             poly_mul(poly_splat(mix), output[f]));
    }
}

} // namespace spectral