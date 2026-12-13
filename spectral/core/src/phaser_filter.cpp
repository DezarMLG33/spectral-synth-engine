#include "spectral/phaser_filter.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

PhaserFilter::PhaserFilter() { reset(); }

void PhaserFilter::reset() {
    for (int s = 0; s < 4; ++s) for (int l = 0; l < 4; ++l) {
        for (int i = 0; i < 4; ++i) stages[s][l].z[i] = 0.0f;
        stages[s][l].coeff = 0.0f;
    }
    lfo_phase = 0.0f;
}

void PhaserFilter::updateCoefficients(float midi_note, float cutoff_mod) {
    center_freq = computeCutoffHz(midi_note, cutoff_mod);
    lfo_phase += 2.0f * 3.14159265f * 0.5f / sample_rate;
    if (lfo_phase > 2.0f * 3.14159265f) lfo_phase -= 2.0f * 3.14159265f;

    float mod_freq = center_freq * std::pow(2.0f, lfo_depth / 12.0f * std::sin(lfo_phase));
    float w = 2.0f * 3.14159265f * mod_freq / sample_rate;
    float g = std::tan(w * 0.5f);
    float a1 = (g - 1.0f) / (g + 1.0f);

    for (int s = 0; s < 4; ++s) {
        for (int l = 0; l < 4; ++l) {
            stages[s][l].coeff = a1;
        }
    }

    for (int s = 0; s < 4; ++s) {
        float phase_offset = s * spread * 2.0f * 3.14159265f;
        float stage_freq = mod_freq * std::pow(2.0f, phase_offset / 12.0f);
        w = 2.0f * 3.14159265f * stage_freq / sample_rate;
        g = std::tan(w * 0.5f);
        stages[s][0].coeff = (g - 1.0f) / (g + 1.0f);
    }
}

void PhaserFilter::process(const poly_float* input, poly_float* output, int num_frames,
                           float midi_note, float cutoff_mod, float resonance_mod) {
    updateCoefficients(midi_note, cutoff_mod);
    float fb = resonance * resonance_mod;

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        poly_float dry = x;

        float out_lanes[4];
        for (int lane = 0; lane < 4; ++lane) {
            float x_lane = x[lane];

            for (int s = 0; s < 4; ++s) {
                float a = stages[s][lane].coeff;
                float z = stages[s][lane].z[lane];

                float y = -a * x_lane - z;
                z = x_lane + a * y;
                stages[s][lane].z[lane] = z;
                x_lane = y;
            }

            out_lanes[lane] = x_lane;
        }

        poly_float y = _mm_set_ps(out_lanes[3], out_lanes[2], out_lanes[1], out_lanes[0]);

        poly_float out = poly_add(y, poly_splat(fb) * y);

        if (blend <= 1.0f) {
            out = poly_add(poly_mul(poly_splat(1.0f - blend), dry), poly_mul(poly_splat(blend), out));
        } else {
            float t = blend - 1.0f;
            poly_float inv = poly_mul(poly_splat(-1.0f), out);
            out = poly_add(poly_mul(poly_splat(1.0f - t), out), poly_mul(poly_splat(t), inv));
        }

        output[f] = out;
    }
}

} // namespace spectral