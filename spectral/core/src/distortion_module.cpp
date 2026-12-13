#include "spectral/distortion_module.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

void DistortionModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    float drive_linear = std::pow(10.0f, drive * 0.05f);
    float output_gain_linear = std::pow(10.0f, output_gain * 0.05f);

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        poly_float y = x;

        // Apply drive
        for (int l = 0; l < 4; ++l) {
            float sample = x[l] * drive_linear;
            float out_sample = 0.0f;

            switch (type) {
                case 0: // Soft clip
                    out_sample = std::tanh(sample);
                    break;
                case 1: // Hard clip
                    out_sample = clamp(sample, -1.0f, 1.0f);
                    break;
                case 2: // Tube
                    out_sample = (1.0f - std::exp(-sample)) / (1.0f + std::exp(-sample));
                    break;
                case 3: // Tape
                    out_sample = 1.5f * sample - 0.5f * sample * sample * sample;
                    out_sample = clamp(out_sample, -1.0f, 1.0f);
                    break;
                case 4: // Wave fold
                    out_sample = std::sin(sample);
                    break;
                case 5: // Rectify
                    out_sample = std::abs(sample);
                    break;
                case 6: // Bit crush
                    out_sample = std::round(sample * 16.0f) / 16.0f;
                    break;
                case 7: // Sample rate reduction
                    if (f % 4 == 0) last_sample[l] = sample;
                    out_sample = last_sample[l];
                    break;
            }

            y[l] = out_sample * output_gain_linear;
        }

        // Mix dry/wet
        output[f] = poly_add(poly_mul(poly_splat(1.0f - mix), x),
                             poly_mul(poly_splat(mix), y));
    }
}

} // namespace spectral