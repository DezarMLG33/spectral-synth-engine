#include "spectral/compressor_module.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

void CompressorModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    float threshold = std::pow(10.0f, threshold_db * 0.05f);
    float attack_coeff = std::exp(-1.0f / (attack_ms * 0.001f * sample_rate));
    float release_coeff = std::exp(-1.0f / (release_ms * 0.001f * sample_rate));
    float knee_linear = std::pow(10.0f, knee_db * 0.05f);
    float makeup = std::pow(10.0f, makeup_db * 0.05f);

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        poly_float abs_x;

        // Compute absolute value per lane
        abs_x = _mm_and_ps(x, _mm_set1_ps(0x7fffffff));

        // Peak detection per lane
        float peak = 0.0f;
        for (int l = 0; l < 4; ++l) {
            float val = abs_x[l];
            peak = std::max(peak, val);
        }

        // Envelope follower
        if (peak > envelope) {
            envelope = peak + (envelope - peak) * attack_coeff;
        } else {
            envelope = peak + (envelope - peak) * release_coeff;
        }

        // Gain reduction calculation
        float gain_db = 0.0f;
        if (envelope > threshold) {
            float over_db = 20.0f * std::log10(envelope / threshold);
            float knee_width = knee_db;
            if (over_db > knee_width) {
                gain_db = -over_db * (1.0f - 1.0f / ratio);
            } else {
                // Soft knee
                float knee_factor = over_db / knee_width;
                gain_db = -over_db * (1.0f - 1.0f / ratio) * knee_factor * knee_factor * (3.0f - 2.0f * knee_factor);
            }
        }

        gain_reduction = std::pow(10.0f, gain_db * 0.05f) * makeup;
        float gr = clamp(gain_reduction, 0.0f, 10.0f);

        output[f] = poly_mul(x, poly_splat(gr));
    }
}

} // namespace spectral