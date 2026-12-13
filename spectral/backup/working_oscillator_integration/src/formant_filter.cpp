#include "spectral/formant_filter.h"
#include "spectral/common.h"

namespace spectral {

FormantFilter::FormantFilter() { reset(); }

void FormantFilter::reset() {}

void FormantFilter::updateFormants(float midi_note) {
    // Simplified - actual formant processing would be more complex
}

void FormantFilter::process(const poly_float* input, poly_float* output, int num_frames,
                            float midi_note, float cutoff_mod, float resonance_mod) {
    updateFormants(midi_note);

    poly_float drive_v = poly_splat(drive);
    poly_float blend_v = poly_splat(blend);

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        x = poly_mul(x, drive_v);
        output[f] = x; // Pass through for now

        if (blend <= 1.0f) {
            output[f] = poly_add(poly_mul(poly_splat(1.0f - blend), input[f]), poly_mul(poly_splat(blend), output[f]));
        } else {
            float t = blend - 1.0f;
            poly_float inv = poly_mul(poly_splat(-1.0f), output[f]);
            output[f] = poly_add(poly_mul(poly_splat(1.0f - t), output[f]), poly_mul(poly_splat(t), inv));
        }
    }
}

} // namespace spectral