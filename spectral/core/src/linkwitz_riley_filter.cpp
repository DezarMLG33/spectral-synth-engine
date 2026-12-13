#include "spectral/linkwitz_riley_filter.h"
#include "spectral/futils.h"
#include <cmath>

namespace spectral {

LinkwitzRileyFilter::LinkwitzRileyFilter(float cutoff) : Processor(), cutoff_(cutoff) {
    for (int s = 0; s < 2; ++s) {
        for (int o = 0; o < 2; ++o) {
            past_in_1_[s][o] = poly_zero();
            past_in_2_[s][o] = poly_zero();
            past_out_1_[s][o] = poly_zero();
            past_out_2_[s][o] = poly_zero();
        }
    }
}

void LinkwitzRileyFilter::reset(poly_float reset_mask) {
    for (int s = 0; s < 2; ++s) {
        for (int o = 0; o < 2; ++o) {
            past_in_1_[s][o] = poly_zero();
            past_in_2_[s][o] = poly_zero();
            past_out_1_[s][o] = poly_zero();
            past_out_2_[s][o] = poly_zero();
        }
    }
}

void LinkwitzRileyFilter::process(int num_samples) {
    const poly_float* audio_in = input(kAudio).source->data();
    poly_float* low_out = output(kAudioLow).data();
    poly_float* high_out = output(kAudioHigh).data();

    // Recompute coefficients in case sample rate changed
    float w = 2.0f * 3.14159265358979323846f * cutoff_ / sample_rate_;
    float wc = std::tan(w * 0.5f);
    float q = 0.54119610014619698f;

    // Stage A
    float theta_a = 3.14159265358979323846f * 0.25f;
    float k_a = wc / std::cos(theta_a);
    float k2_a = k_a * k_a;
    float norm_a = 1.0f / (1.0f + k_a / q + k2_a);

    float low_b0_a = k2_a * norm_a;
    float low_b1_a = 2.0f * k2_a * norm_a;
    float low_b2_a = k2_a * norm_a;
    float low_a1_a = 2.0f * (k2_a - 1.0f) * norm_a;
    float low_a2_a = (1.0f - k_a / q + k2_a) * norm_a;

    float high_b0_a = 1.0f * norm_a;
    float high_b1_a = -2.0f * norm_a;
    float high_b2_a = 1.0f * norm_a;
    float high_a1_a = 2.0f * (k2_a - 1.0f) * norm_a;
    float high_a2_a = (1.0f - k_a / q + k2_a) * norm_a;

    // Stage B
    float theta_b = 3.14159265358979323846f * 0.75f;
    float k_b = wc / std::cos(theta_b);
    float k2_b = k_b * k_b;
    float norm_b = 1.0f / (1.0f + k_b / q + k2_b);

    float low_b0_b = k2_b * norm_b;
    float low_b1_b = 2.0f * k2_b * norm_b;
    float low_b2_b = k2_b * norm_b;
    float low_a1_b = 2.0f * (k2_b - 1.0f) * norm_b;
    float low_a2_b = (1.0f - k_b / q + k2_b) * norm_b;

    float high_b0_b = 1.0f * norm_b;
    float high_b1_b = -2.0f * norm_b;
    float high_b2_b = 1.0f * norm_b;
    float high_a1_b = 2.0f * (k2_b - 1.0f) * norm_b;
    float high_a2_b = (1.0f - k_b / q + k2_b) * norm_b;

    // Pre-splat coefficients
    poly_float lb0_a = poly_splat(low_b0_a);
    poly_float lb1_a = poly_splat(low_b1_a);
    poly_float lb2_a = poly_splat(low_b2_a);
    poly_float la1_a = poly_splat(low_a1_a);
    poly_float la2_a = poly_splat(low_a2_a);

    poly_float hb0_a = poly_splat(high_b0_a);
    poly_float hb1_a = poly_splat(high_b1_a);
    poly_float hb2_a = poly_splat(high_b2_a);
    poly_float ha1_a = poly_splat(high_a1_a);
    poly_float ha2_a = poly_splat(high_a2_a);

    poly_float lb0_b = poly_splat(low_b0_b);
    poly_float lb1_b = poly_splat(low_b1_b);
    poly_float lb2_b = poly_splat(low_b2_b);
    poly_float la1_b = poly_splat(low_a1_b);
    poly_float la2_b = poly_splat(low_a2_b);

    poly_float hb0_b = poly_splat(high_b0_b);
    poly_float hb1_b = poly_splat(high_b1_b);
    poly_float hb2_b = poly_splat(high_b2_b);
    poly_float ha1_b = poly_splat(high_a1_b);
    poly_float ha2_b = poly_splat(high_a2_b);

    for (int i = 0; i < num_samples; ++i) {
        poly_float x = audio_in[i];

        // Process lowpass - Stage A
        poly_float in_l = x;
        poly_float out_l_a = poly_add(poly_mul(lb0_a, in_l),
                                     poly_sub(poly_mul(lb1_a, past_in_1_[0][0]), poly_mul(lb2_a, past_in_2_[0][0])));
        out_l_a = poly_sub(out_l_a, poly_add(poly_mul(la1_a, past_out_1_[0][0]), poly_mul(la2_a, past_out_2_[0][0])));

        past_in_2_[0][0] = past_in_1_[0][0];
        past_in_1_[0][0] = in_l;
        past_out_2_[0][0] = past_out_1_[0][0];
        past_out_1_[0][0] = out_l_a;

        // Process highpass - Stage A
        poly_float in_h = x;
        poly_float out_h_a = poly_add(poly_mul(hb0_a, in_h),
                                     poly_sub(poly_mul(hb1_a, past_in_1_[0][1]), poly_mul(hb2_a, past_in_2_[0][1])));
        out_h_a = poly_sub(out_h_a, poly_add(poly_mul(ha1_a, past_out_1_[0][1]), poly_mul(ha2_a, past_out_2_[0][1])));

        past_in_2_[0][1] = past_in_1_[0][1];
        past_in_1_[0][1] = in_h;
        past_out_2_[0][1] = past_out_1_[0][1];
        past_out_1_[0][1] = out_h_a;

        // Process lowpass - Stage B
        in_l = out_l_a;
        poly_float out_l_b = poly_add(poly_mul(lb0_b, in_l),
                                     poly_sub(poly_mul(lb1_b, past_in_1_[1][0]), poly_mul(lb2_b, past_in_2_[1][0])));
        out_l_b = poly_sub(out_l_b, poly_add(poly_mul(la1_b, past_out_1_[1][0]), poly_mul(la2_b, past_out_2_[1][0])));

        past_in_2_[1][0] = past_in_1_[1][0];
        past_in_1_[1][0] = in_l;
        past_out_2_[1][0] = past_out_1_[1][0];
        past_out_1_[1][0] = out_l_b;

        // Process highpass - Stage B
        in_h = out_h_a;
        poly_float out_h_b = poly_add(poly_mul(hb0_b, in_h),
                                     poly_sub(poly_mul(hb1_b, past_in_1_[1][1]), poly_mul(hb2_b, past_in_2_[1][1])));
        out_h_b = poly_sub(out_h_b, poly_add(poly_mul(ha1_b, past_out_1_[1][1]), poly_mul(ha2_b, past_out_2_[1][1])));

        past_in_2_[1][1] = past_in_1_[1][1];
        past_in_1_[1][1] = in_h;
        past_out_2_[1][1] = past_out_1_[1][1];
        past_out_1_[1][1] = out_h_b;

        low_out[i] = out_l_b;
        high_out[i] = out_h_b;
    }
}

} // namespace spectral