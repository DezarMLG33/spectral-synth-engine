#include "spectral/digital_svf.h"
#include "spectral/common.h"

namespace spectral {

DigitalSvf::DigitalSvf() {
    reset();
}

void DigitalSvf::reset() {
    for (int i = 0; i < 4; ++i) {
        ic1eq[i] = poly_zero();
        ic2eq[i] = poly_zero();
    }
}

void DigitalSvf::updateCoefficients(float norm_freq, float res) {
    f = 2.0f * std::sin(3.14159265f * norm_freq);
    q = res * 2.0f;
    damp = std::min(2.0f - f, 1.0f);
}

void DigitalSvf::process(const poly_float* input, poly_float* output, int num_frames,
                         float midi_note, float cutoff_mod, float resonance_mod) {
    float norm_freq = computeNormalizedFreq(midi_note, cutoff_mod);
    float res = mapResonance(resonance + resonance_mod);
    updateCoefficients(norm_freq, res);

    poly_float f_v = poly_splat(f);
    poly_float q_v = poly_splat(q);
    poly_float damp_v = poly_splat(damp);
    poly_float drive_v = poly_splat(drive);
    poly_float gain_v = poly_splat(gain);
    poly_float blend_v = poly_splat(blend);

    for (int f_idx = 0; f_idx < num_frames; ++f_idx) {
        poly_float x = input[f_idx];
        poly_float y = poly_zero();

        // Process each lane separately (unrolled for compile-time shuffle constants)
        {
            // Lane 0
            poly_float x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(0, 0, 0, 0));
            x_lane = poly_mul(x_lane, drive_v);

            poly_float lowpass = ic1eq[0];
            poly_float bandpass = ic2eq[0];

            poly_float hp = poly_sub(x_lane, poly_add(lowpass, poly_mul(q_v, bandpass)));
            poly_float bp = poly_add(poly_mul(f_v, hp), bandpass);
            poly_float lp = poly_add(poly_mul(f_v, bp), lowpass);

            lp = poly_mul(lp, damp_v);
            bp = poly_mul(bp, damp_v);

            ic1eq[0] = lp;
            ic2eq[0] = bp;

            poly_float out_lane = getOutputLane(lp, hp, bp, x_lane, gain_v, blend_v);
            y = _mm_insert_ps(y, out_lane, 0);
        }
        {
            // Lane 1
            poly_float x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(1, 1, 1, 1));
            x_lane = poly_mul(x_lane, drive_v);

            poly_float lowpass = ic1eq[1];
            poly_float bandpass = ic2eq[1];

            poly_float hp = poly_sub(x_lane, poly_add(lowpass, poly_mul(q_v, bandpass)));
            poly_float bp = poly_add(poly_mul(f_v, hp), bandpass);
            poly_float lp = poly_add(poly_mul(f_v, bp), lowpass);

            lp = poly_mul(lp, damp_v);
            bp = poly_mul(bp, damp_v);

            ic1eq[1] = lp;
            ic2eq[1] = bp;

            poly_float out_lane = getOutputLane(lp, hp, bp, x_lane, gain_v, blend_v);
            y = _mm_insert_ps(y, out_lane, 1);
        }
        {
            // Lane 2
            poly_float x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(2, 2, 2, 2));
            x_lane = poly_mul(x_lane, drive_v);

            poly_float lowpass = ic1eq[2];
            poly_float bandpass = ic2eq[2];

            poly_float hp = poly_sub(x_lane, poly_add(lowpass, poly_mul(q_v, bandpass)));
            poly_float bp = poly_add(poly_mul(f_v, hp), bandpass);
            poly_float lp = poly_add(poly_mul(f_v, bp), lowpass);

            lp = poly_mul(lp, damp_v);
            bp = poly_mul(bp, damp_v);

            ic1eq[2] = lp;
            ic2eq[2] = bp;

            poly_float out_lane = getOutputLane(lp, hp, bp, x_lane, gain_v, blend_v);
            y = _mm_insert_ps(y, out_lane, 2);
        }
        {
            // Lane 3
            poly_float x_lane = _mm_shuffle_ps(x, x, _MM_SHUFFLE(3, 3, 3, 3));
            x_lane = poly_mul(x_lane, drive_v);

            poly_float lowpass = ic1eq[3];
            poly_float bandpass = ic2eq[3];

            poly_float hp = poly_sub(x_lane, poly_add(lowpass, poly_mul(q_v, bandpass)));
            poly_float bp = poly_add(poly_mul(f_v, hp), bandpass);
            poly_float lp = poly_add(poly_mul(f_v, bp), lowpass);

            lp = poly_mul(lp, damp_v);
            bp = poly_mul(bp, damp_v);

            ic1eq[3] = lp;
            ic2eq[3] = bp;

            poly_float out_lane = getOutputLane(lp, hp, bp, x_lane, gain_v, blend_v);
            y = _mm_insert_ps(y, out_lane, 3);
        }

        output[f_idx] = y;
    }
}

    poly_float DigitalSvf::getOutputLane(poly_float lp, poly_float hp, poly_float bp, poly_float x_lane,
                              poly_float gain_v, poly_float blend_v) const {
        poly_float out_lane;
        switch (style) {
            case SvfStyle::kLowPass:  out_lane = lp; break;
            case SvfStyle::kHighPass: out_lane = hp; break;
            case SvfStyle::kBandPass: out_lane = bp; break;
            case SvfStyle::kNotch:    out_lane = poly_add(x_lane, poly_mul(poly_splat(-1.0f), bp)); break;
            case SvfStyle::kPeak:     out_lane = poly_add(lp, hp); break;
            case SvfStyle::kLowShelf: out_lane = poly_add(lp, poly_mul(poly_splat(gain - 1.0f), bp)); break;
            case SvfStyle::kHighShelf:out_lane = poly_add(hp, poly_mul(poly_splat(gain - 1.0f), bp)); break;
            default: out_lane = lp; break;
        }

        out_lane = poly_mul(out_lane, gain_v);

        poly_float dry = x_lane;
        if (blend <= 1.0f) {
            out_lane = poly_add(poly_mul(poly_splat(1.0f - blend), dry), poly_mul(poly_splat(blend), out_lane));
        } else {
            float t = blend - 1.0f;
            poly_float inv = poly_mul(poly_splat(-1.0f), out_lane);
            out_lane = poly_add(poly_mul(poly_splat(1.0f - t), out_lane), poly_mul(poly_splat(t), inv));
        }
        return out_lane;
    }

} // namespace spectral