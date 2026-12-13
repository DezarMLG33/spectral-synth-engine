#include "spectral/comb_filter.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

CombFilter::CombFilter() {
    for (int l = 0; l < 4; ++l) {
        delay_mem[l].resize(8820);
        fb_filter[l].reset();
    }
    reset();
}

void CombFilter::reset() {
    for (int l = 0; l < 4; ++l) {
        delay_mem[l].clear();
        fb_filter[l].reset();
    }
}

void CombFilter::updateDelay(float midi_note) {
    float freq = computeCutoffHz(midi_note, 0.0f);
    delay_time = 1.0f / freq * sample_rate;
}

void CombFilter::process(const poly_float* input, poly_float* output, int num_frames,
                         float midi_note, float /*cutoff_mod*/, float resonance_mod) {
    updateDelay(midi_note);
    float res = mapResonance(resonance + resonance_mod);
    feedback = res * 0.95f;

    for (int l = 0; l < 4; ++l) fb_filter[l].setCoeff(0.99f);

    float fb_scalar = feedback;

    for (int f = 0; f < num_frames; ++f) {
        poly_float x = input[f];
        x = poly_mul(x, poly_splat(drive));

        float out_lanes[4];

        for (int lane = 0; lane < 4; ++lane) {
            float x_lane = x[lane];

            poly_float delayed_l, delayed_r;
            delay_mem[lane].read(delay_time, delayed_l, delayed_r);
            float delayed_l_scalar = delayed_l[lane];

            float fb = fb_scalar * delayed_l_scalar;
            fb = fb_filter[lane].processLP(poly_splat(fb), lane)[lane];

            float in_fb = x_lane + fb;
            delay_mem[lane].write(poly_splat(in_fb), poly_splat(in_fb));

            float out_lane = 0.0f;
            switch (style) {
                case CombStyle::kComb: out_lane = x_lane + fb; break;
                case CombStyle::kPositiveFlange: out_lane = x_lane + delayed_l_scalar; break;
                case CombStyle::kNegativeFlange: out_lane = x_lane - delayed_l_scalar; break;
                default: out_lane = x_lane; break;
            }

            if (blend <= 1.0f) {
                out_lane = (1.0f - blend) * x_lane + blend * out_lane;
            } else {
                float t = blend - 1.0f;
                float inv = -out_lane;
                out_lane = (1.0f - t) * out_lane + t * inv;
            }

            out_lanes[lane] = out_lane;
        }

        output[f] = _mm_set_ps(out_lanes[3], out_lanes[2], out_lanes[1], out_lanes[0]);
    }
}

} // namespace spectral