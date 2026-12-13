#include "spectral/random_lfo.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

// Simple Xorshift RNG to avoid std::mt19937 static init issues
static uint32_t rng_state = 123456789;

static float randomFloat() {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return (rng_state & 0xFFFFFF) / 16777216.0f * 2.0f - 1.0f;
}

static float randomFloat01() {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return (rng_state & 0xFFFFFF) / 16777216.0f;
}

RandomLfo::RandomLfo() { reset(); }

void RandomLfo::reset() {
    phase = 0.0f;
    sh_value = 0.0f;
    sh_counter = 0;
    lorenz_x = 0.1f; lorenz_y = 0.0f; lorenz_z = 0.0f;
}

void RandomLfo::trigger(float midi_note) {
    phase = 0.0f;
    sh_counter = 0;
    updateFrequency(midi_note);
}

void RandomLfo::updateFrequency(float midi_note) {
    float freq_hz;
    if (sync == 0) {
        freq_hz = 1.0f / frequency;
    } else {
        float beat_time = 1.0f / beats_per_second;
        freq_hz = (1.0f / (beat_time * tempo));
    }
    phase_inc = freq_hz / sample_rate;
}

float RandomLfo::process(float midi_note) {
    updateFrequency(midi_note);
    float val = 0.0f;

    switch (style) {
        case kPerlin:
            val = perlinNoise(phase * 10.0f);
            break;
        case kSampleHold:
            if (sh_counter <= 0) {
                sh_value = randomFloat();
                sh_counter = static_cast<int>(1.0f / phase_inc);
            }
            sh_counter--;
            val = sh_value;
            break;
        case kSine: {
            static float target = 0.0f;
            static float current = 0.0f;
            if (sh_counter <= 0) {
                target = randomFloat();
                sh_counter = static_cast<int>(1.0f / phase_inc);
            }
            sh_counter--;
            current += (target - current) * 0.1f;
            val = current;
            break;
        }
        case kLorenz:
            val = lorenzStep() * 0.1f;
            break;
    }

    phase += phase_inc;
    if (phase > 1000.0f) phase -= 1000.0f;

    return val;
}

float RandomLfo::perlinNoise(float x) {
    int xi = static_cast<int>(x) & 255;
    float xf = x - static_cast<int>(x);
    float u = xf * xf * (3.0f - 2.0f * xf);

    auto hash = [](int n) -> float {
        n = (n ^ 61) ^ (n >> 16);
        n = n * 9;
        n = n ^ (n >> 4);
        n = n * 0x27d4eb2d;
        n = n ^ (n >> 15);
        return (n & 0x7fffffff) / 2147483647.0f * 2.0f - 1.0f;
    };

    float a = hash(xi);
    float b = hash(xi + 1);
    return a + (b - a) * u;
}

float RandomLfo::lorenzStep() {
    float dx = lorenz_sigma * (lorenz_y - lorenz_x) * lorenz_dt;
    float dy = (lorenz_x * (lorenz_rho - lorenz_z) - lorenz_y) * lorenz_dt;
    float dz = (lorenz_x * lorenz_y - lorenz_beta * lorenz_z) * lorenz_dt;

    lorenz_x += dx;
    lorenz_y += dy;
    lorenz_z += dz;

    return lorenz_x * 0.01f;
}

void RandomLfo::processAudio(poly_float* output, int num_frames, float midi_note) {
    for (int f = 0; f < num_frames; ++f) {
        output[f] = poly_splat(process(midi_note));
    }
}

} // namespace spectral