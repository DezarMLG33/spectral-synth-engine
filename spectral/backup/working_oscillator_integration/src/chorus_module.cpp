#include "spectral/chorus_module.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

void ChorusModule::initDelays(float sample_rate) {
    for (int i = 0; i < voices; ++i) {
        int max_delay = static_cast<int>(0.05f * sample_rate);
        delays[i].buffer = std::make_unique<poly_float[]>(max_delay);
        delays[i].max_delay = max_delay;
        for (int j = 0; j < max_delay; ++j) {
            delays[i].buffer[j] = poly_zero();
        }
        delays[i].write_pos = 0;
        delays[i].delay_base = 0.015f + i * 0.005f;
        delays[i].delay_mod = depth * 0.005f;
        delays[i].lfo_phase = i * 2.0f * 3.14159265f / voices;
    }
}

void ChorusModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    if (!initialized) {
        initDelays(sample_rate);
        initialized = true;
    }

    float lfo_inc = 2.0f * 3.14159265f * rate / sample_rate;

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        poly_float sum = poly_zero();

        for (int i = 0; i < voices; ++i) {
            DelayLine& dl = delays[i];

            float mod = std::sin(dl.lfo_phase) * dl.delay_mod;
            float delay = dl.delay_base + mod;
            int delay_samples = static_cast<int>(delay * sample_rate);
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

        poly_float wet = poly_mul(poly_splat(1.0f / voices), sum);
        poly_float fb = poly_mul(poly_splat(feedback), wet);

        output[f] = poly_add(poly_mul(poly_splat(1.0f - mix), x),
                             poly_mul(poly_splat(mix), poly_add(wet, fb)));
    }
}

} // namespace spectral