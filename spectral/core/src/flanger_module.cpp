#include "spectral/flanger_module.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

void FlangerModule::initDelays(float sample_rate) {
    int max_delay = static_cast<int>(0.01f * sample_rate);
    for (int i = 0; i < 2; ++i) {
        delays[i].buffer = std::make_unique<poly_float[]>(max_delay);
        delays[i].max_delay = max_delay;
        for (int j = 0; j < max_delay; ++j) {
            delays[i].buffer[j] = poly_zero();
        }
        delays[i].write_pos = 0;
        delays[i].lfo_phase = i * 3.14159265f * phase;
    }
}

void FlangerModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    if (!initialized) {
        initDelays(sample_rate);
        initialized = true;
    }

    float lfo_inc = 2.0f * 3.14159265f * rate / sample_rate;
    float max_delay_time = 0.005f; // 5ms base
    float depth_time = max_delay_time * depth;

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        poly_float sum = poly_zero();

        for (int i = 0; i < (stereo ? 2 : 1); ++i) {
            DelayLine& dl = delays[i];

            float mod = std::sin(dl.lfo_phase) * depth_time;
            int delay_samples = static_cast<int>(mod * sample_rate);
            delay_samples = clamp(delay_samples, 1, dl.max_delay - 1);

            int read_pos = dl.write_pos - delay_samples;
            if (read_pos < 0) read_pos += dl.max_delay;

            poly_float delayed = dl.buffer[read_pos];
            sum = poly_add(sum, delayed);

            dl.buffer[dl.write_pos] = x;
            dl.write_pos = (dl.write_pos + 1) % dl.max_delay;

            dl.lfo_phase += lfo_inc;
            if (dl.lfo_phase > 2.0f * 3.14159265f) dl.lfo_phase -= 2.0f * 3.14159265f;
        }

        poly_float fb = poly_mul(poly_splat(feedback), sum);
        output[f] = poly_add(poly_mul(poly_splat(1.0f - mix), x),
                             poly_mul(poly_splat(mix), poly_add(sum, fb)));
    }
}

} // namespace spectral