#include "spectral/digital_svf.h"
#include "spectral/futils.h"
#include "spectral/poly_values.h"

namespace spectral {

const DigitalSvf::SvfCoefficientLookup DigitalSvf::svf_coefficient_lookup_;

DigitalSvf::DigitalSvf() :
    min_resonance_(0.5f), max_resonance_(16.0f),
    basic_(false), drive_compensation_(true),
    sample_rate_(44100.0f) {
    hardReset();
}

void DigitalSvf::hardReset() {
    ic1eq_pre_ = poly_zero();
    ic2eq_pre_ = poly_zero();
    ic1eq_ = poly_zero();
    ic2eq_ = poly_zero();
    resonance_ = poly_splat(1.0f);
    blends1_.hardReset();
    blends2_.hardReset();
    low_amount_ = poly_zero();
    band_amount_ = poly_zero();
    high_amount_ = poly_zero();
    drive_ = poly_zero();
    post_multiply_ = poly_zero();
}

void DigitalSvf::setupFilter(const FilterState& filter_state) {
    midi_cutoff_ = filter_state.midi_cutoff;
    poly_float cutoff = futils::midiNoteToFrequency(filter_state.midi_cutoff);
    float min_nyquist = sample_rate_ * futils::kMinNyquistMult;
    cutoff = poly_max(poly_min(cutoff, poly_splat(min_nyquist)), poly_splat(DigitalSvf::kMinCutoff));

    poly_float gain_decibels = poly_max(poly_min(filter_state.gain, poly_splat(kMaxGain)), poly_splat(kMinGain));
    poly_float gain_amplitude = futils::dbToMagnitude(gain_decibels);

    poly_float resonance_percent = poly_max(poly_min(filter_state.resonance_percent, poly_splat(1.0f)), poly_zero());
    poly_float resonance_adjust = poly_mul(poly_mul(resonance_percent, resonance_percent), resonance_percent);
    poly_float min_res = poly_splat(min_resonance_);
    poly_float max_res = poly_splat(max_resonance_);
    poly_float resonance = poly_interpolate(min_res, max_res, resonance_adjust);

    if (drive_compensation_) {
        drive_ = poly_div(filter_state.drive, poly_mul_add(poly_splat(2.0f), resonance_adjust, poly_splat(1.0f)));
    } else {
        drive_ = filter_state.drive;
    }

    post_multiply_ = poly_div(gain_amplitude, poly_sqrt(filter_state.drive));
    resonance_ = poly_div(poly_splat(1.0f), resonance);

    poly_float blend = poly_max(poly_min(poly_sub(filter_state.pass_blend, poly_splat(1.0f)), poly_splat(1.0f)), poly_splat(-1.0f));

    if (filter_state.style == FilterState::kDualNotchBand) {
        poly_float t = poly_mul_add(poly_splat(0.5f), blend, poly_splat(0.5f));
        poly_float drive_t = poly_min(poly_add(poly_splat(1.0f), poly_neg(blend)), poly_splat(1.0f));
        poly_float drive_mult = poly_sub(poly_splat(2.0f), t);
        drive_ = poly_interpolate(filter_state.drive, poly_mul(drive_, drive_mult), drive_t);

        low_amount_ = t;
        band_amount_ = poly_zero();
        high_amount_ = poly_splat(1.0f);
    }
    else if (filter_state.style == FilterState::kNotchPassSwap) {
        poly_float drive_t = poly_abs(blend);
        drive_ = poly_interpolate(filter_state.drive, drive_, drive_t);

        low_amount_ = poly_min(poly_add(poly_splat(1.0f), poly_neg(blend)), poly_splat(1.0f));
        band_amount_ = poly_zero();
        high_amount_ = poly_min(poly_add(blend, poly_splat(1.0f)), poly_splat(1.0f));
    }
    else if (filter_state.style == FilterState::kBandPeakNotch) {
        poly_float drive_t = poly_min(poly_add(poly_splat(1.0f), poly_neg(blend)), poly_splat(1.0f));
        drive_ = poly_interpolate(filter_state.drive, drive_, drive_t);

        poly_float drive_inv_t = poly_sub(poly_splat(1.0f), drive_t);
        poly_float mult = poly_sqrt(poly_mul_add(poly_splat(0.5f), poly_mul(drive_inv_t, drive_inv_t), poly_splat(0.5f)));
        poly_float peak_band_value = poly_neg(poly_max(poly_zero(), poly_neg(blend)));
        low_amount_ = poly_mul(mult, poly_add(peak_band_value, poly_splat(1.0f)));
        band_amount_ = poly_mul(mult, poly_mul(poly_add(poly_sub(peak_band_value, blend), poly_splat(1.0f)), poly_splat(2.0f)));
        high_amount_ = low_amount_;
    }
    else if (filter_state.style == FilterState::kShelving) {
        drive_ = poly_splat(1.0f);
        post_multiply_ = poly_splat(1.0f);
        poly_float low_bell_t = poly_max(poly_min(poly_add(blend, poly_splat(1.0f)), poly_splat(1.0f)), poly_zero());
        poly_float bell_high_t = poly_max(poly_min(blend, poly_splat(1.0f)), poly_zero());
        poly_float band_t = poly_sub(poly_splat(1.0f), poly_mul(blend, blend));

        poly_float amplitude_sqrt = poly_sqrt(gain_amplitude);
        poly_float amplitude_quartic = poly_sqrt(amplitude_sqrt);
        poly_float mult_adjust = futils::pow(amplitude_quartic, blend);

        low_amount_ = poly_interpolate(gain_amplitude, poly_splat(1.0f), low_bell_t);
        high_amount_ = poly_interpolate(poly_splat(1.0f), gain_amplitude, bell_high_t);
        band_amount_ = poly_mul(poly_mul(resonance_, amplitude_sqrt), poly_interpolate(poly_splat(1.0f), amplitude_sqrt, band_t));
        midi_cutoff_ = poly_add(midi_cutoff_, futils::ratioToMidiTranspose(mult_adjust));
    }
    else {
        band_amount_ = poly_sqrt(poly_sub(poly_splat(1.0f), poly_mul(blend, blend)));
        poly_float blend_mask = poly_lt(blend, poly_zero());
        low_amount_ = poly_and(poly_neg(blend), blend_mask);
        high_amount_ = poly_andnot(blend_mask, blend);
    }

    blends1_.v0 = poly_zero();
    blends1_.v1 = band_amount_;
    blends1_.v2 = low_amount_;

    blends2_.v0 = poly_zero();
    blends2_.v1 = band_amount_;
    blends2_.v2 = high_amount_;

    blends1_.v0 = poly_add(blends1_.v0, high_amount_);
    blends1_.v1 = poly_add(blends1_.v1, poly_neg(poly_mul(resonance_, high_amount_)));
    blends1_.v2 = poly_sub(blends1_.v2, high_amount_);

    blends2_.v0 = poly_add(blends2_.v0, low_amount_);
    blends2_.v1 = poly_add(blends2_.v1, poly_neg(poly_mul(resonance_, low_amount_)));
    blends2_.v2 = poly_sub(blends2_.v2, low_amount_);
}

void DigitalSvf::processWithInput(const poly_float* audio_in, poly_float* audio_out, int num_samples) {
    FilterValues blends1 = blends1_;
    FilterValues blends2 = blends2_;
    poly_float current_resonance = resonance_;
    poly_float current_drive = drive_;
    poly_float current_post_multiply = post_multiply_;

    float sample_inc = 1.0f / num_samples;
    FilterValues delta_blends1 = blends1_.getDelta(blends1, sample_inc);
    FilterValues delta_blends2 = blends2_.getDelta(blends2, sample_inc);
    poly_float delta_resonance = poly_mul(poly_sub(resonance_, current_resonance), poly_splat(sample_inc));
    poly_float delta_drive = poly_mul(poly_sub(drive_, current_drive), poly_splat(sample_inc));
    poly_float delta_post_multiply = poly_mul(poly_sub(post_multiply_, current_post_multiply), poly_splat(sample_inc));

    const poly_float* midi_cutoff_buffer = nullptr;  // Will be set by caller for control-rate
    // For now, use constant midi_cutoff (control-rate)
    poly_float base_midi = midi_cutoff_;
    poly_float base_frequency = poly_mul(futils::midiNoteToFrequency(base_midi), poly_splat(1.0f / sample_rate_));

    // Select process function based on style
    // Note: style needs to be known - for now assume k12Db as default
    process12(audio_in, audio_out, num_samples, current_resonance, current_drive, current_post_multiply, blends1);
}

void DigitalSvf::process12(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                           poly_float current_resonance, poly_float current_drive,
                           poly_float current_post_multiply, FilterValues& blends) {
    float sample_inc = 1.0f / num_samples;
    FilterValues delta_blends = blends.getDelta(blends1_, sample_inc);
    poly_float delta_resonance = poly_mul(poly_sub(resonance_, current_resonance), poly_splat(sample_inc));
    poly_float delta_drive = poly_mul(poly_sub(drive_, current_drive), poly_splat(sample_inc));
    poly_float delta_post_multiply = poly_mul(poly_sub(post_multiply_, current_post_multiply), poly_splat(sample_inc));

    const SvfCoefficientLookup* coefficient_lookup = &DigitalSvf::svf_coefficient_lookup_;
    poly_float base_midi = midi_cutoff_;
    poly_float base_frequency = poly_mul(futils::midiNoteToFrequency(base_midi), poly_splat(1.0f / sample_rate_));

    for (int i = 0; i < num_samples; ++i) {
        // For control-rate: use base frequency without per-sample modulation
        poly_float frequency = poly_min(poly_mul(base_frequency, futils::midiOffsetToRatio(poly_zero())), poly_splat(1.0f));
        poly_float coefficient = coefficient_lookup->cubicLookup(frequency);

        blends.increment(delta_blends);
        current_resonance = poly_add(current_resonance, delta_resonance);
        current_drive = poly_add(current_drive, delta_drive);
        current_post_multiply = poly_add(current_post_multiply, delta_post_multiply);

        audio_out[i] = poly_mul(tick(audio_in[i], coefficient, current_resonance, current_drive, blends), current_post_multiply);
    }
}

void DigitalSvf::processBasic12(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                                poly_float current_resonance, poly_float current_drive,
                                poly_float current_post_multiply, FilterValues& blends) {
    float sample_inc = 1.0f / num_samples;
    FilterValues delta_blends = blends.getDelta(blends1_, sample_inc);
    poly_float delta_resonance = poly_mul(poly_sub(resonance_, current_resonance), poly_splat(sample_inc));
    poly_float delta_drive = poly_mul(poly_sub(drive_, current_drive), poly_splat(sample_inc));
    poly_float delta_post_multiply = poly_mul(poly_sub(post_multiply_, current_post_multiply), poly_splat(sample_inc));

    const SvfCoefficientLookup* coefficient_lookup = &DigitalSvf::svf_coefficient_lookup_;
    poly_float base_midi = midi_cutoff_;
    poly_float base_frequency = poly_mul(futils::midiNoteToFrequency(base_midi), poly_splat(1.0f / sample_rate_));

    for (int i = 0; i < num_samples; ++i) {
        poly_float frequency = poly_min(poly_mul(base_frequency, futils::midiOffsetToRatio(poly_zero())), poly_splat(1.0f));
        poly_float coefficient = coefficient_lookup->cubicLookup(frequency);

        blends.increment(delta_blends);
        current_resonance = poly_add(current_resonance, delta_resonance);
        current_drive = poly_add(current_drive, delta_drive);
        current_post_multiply = poly_add(current_post_multiply, delta_post_multiply);

        audio_out[i] = poly_mul(tickBasic(audio_in[i], coefficient, current_resonance, current_drive, blends), current_post_multiply);
    }
}

void DigitalSvf::process24(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                           poly_float current_resonance, poly_float current_drive,
                           poly_float current_post_multiply, FilterValues& blends) {
    float sample_inc = 1.0f / num_samples;
    FilterValues delta_blends = blends.getDelta(blends1_, sample_inc);
    poly_float delta_resonance = poly_mul(poly_sub(resonance_, current_resonance), poly_splat(sample_inc));
    poly_float delta_drive = poly_mul(poly_sub(drive_, current_drive), poly_splat(sample_inc));
    poly_float delta_post_multiply = poly_mul(poly_sub(post_multiply_, current_post_multiply), poly_splat(sample_inc));

    const SvfCoefficientLookup* coefficient_lookup = &DigitalSvf::svf_coefficient_lookup_;
    poly_float base_midi = midi_cutoff_;
    poly_float base_frequency = poly_mul(futils::midiNoteToFrequency(base_midi), poly_splat(1.0f / sample_rate_));

    for (int i = 0; i < num_samples; ++i) {
        poly_float frequency = poly_min(poly_mul(base_frequency, futils::midiOffsetToRatio(poly_zero())), poly_splat(1.0f));
        poly_float coefficient = coefficient_lookup->cubicLookup(frequency);

        blends.increment(delta_blends);
        current_resonance = poly_add(current_resonance, delta_resonance);
        current_drive = poly_add(current_drive, delta_drive);
        current_post_multiply = poly_add(current_post_multiply, delta_post_multiply);

        poly_float result = tick24(audio_in[i], coefficient, current_resonance, current_drive, blends);
        audio_out[i] = poly_mul(result, current_post_multiply);
    }
}

void DigitalSvf::processBasic24(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                                poly_float current_resonance, poly_float current_drive,
                                poly_float current_post_multiply, FilterValues& blends) {
    float sample_inc = 1.0f / num_samples;
    FilterValues delta_blends = blends.getDelta(blends1_, sample_inc);
    poly_float delta_resonance = poly_mul(poly_sub(resonance_, current_resonance), poly_splat(sample_inc));
    poly_float delta_drive = poly_mul(poly_sub(drive_, current_drive), poly_splat(sample_inc));
    poly_float delta_post_multiply = poly_mul(poly_sub(post_multiply_, current_post_multiply), poly_splat(sample_inc));

    const SvfCoefficientLookup* coefficient_lookup = &DigitalSvf::svf_coefficient_lookup_;
    poly_float base_midi = midi_cutoff_;
    poly_float base_frequency = poly_mul(futils::midiNoteToFrequency(base_midi), poly_splat(1.0f / sample_rate_));

    for (int i = 0; i < num_samples; ++i) {
        poly_float frequency = poly_min(poly_mul(base_frequency, futils::midiOffsetToRatio(poly_zero())), poly_splat(1.0f));
        poly_float coefficient = coefficient_lookup->cubicLookup(frequency);

        blends.increment(delta_blends);
        current_resonance = poly_add(current_resonance, delta_resonance);
        current_drive = poly_add(current_drive, delta_drive);
        current_post_multiply = poly_add(current_post_multiply, delta_post_multiply);

        poly_float result = tickBasic24(audio_in[i], coefficient, current_resonance, current_drive, blends);
        audio_out[i] = poly_mul(result, current_post_multiply);
    }
}

void DigitalSvf::processDual(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                             poly_float current_resonance, poly_float current_drive,
                             poly_float current_post_multiply,
                             FilterValues& blends1, FilterValues& blends2) {
    float sample_inc = 1.0f / num_samples;
    FilterValues delta_blends1 = blends1.getDelta(blends1_, sample_inc);
    FilterValues delta_blends2 = blends2.getDelta(blends2_, sample_inc);
    poly_float delta_resonance = poly_mul(poly_sub(resonance_, current_resonance), poly_splat(sample_inc));
    poly_float delta_drive = poly_mul(poly_sub(drive_, current_drive), poly_splat(sample_inc));
    poly_float delta_post_multiply = poly_mul(poly_sub(post_multiply_, current_post_multiply), poly_splat(sample_inc));

    const SvfCoefficientLookup* coefficient_lookup = &DigitalSvf::svf_coefficient_lookup_;
    poly_float base_midi = midi_cutoff_;
    poly_float base_frequency = poly_mul(futils::midiNoteToFrequency(base_midi), poly_splat(1.0f / sample_rate_));

    for (int i = 0; i < num_samples; ++i) {
        poly_float frequency = poly_min(poly_mul(base_frequency, futils::midiOffsetToRatio(poly_zero())), poly_splat(1.0f));
        poly_float coefficient = coefficient_lookup->cubicLookup(frequency);

        blends1.increment(delta_blends1);
        blends2.increment(delta_blends2);
        current_resonance = poly_add(current_resonance, delta_resonance);
        current_drive = poly_add(current_drive, delta_drive);
        current_post_multiply = poly_add(current_post_multiply, delta_post_multiply);

        poly_float result = tickDual(audio_in[i], coefficient, current_resonance, current_drive, blends1, blends2);
        audio_out[i] = poly_mul(result, current_post_multiply);
    }
}

FORCE_INLINE poly_float DigitalSvf::tick(poly_float audio_in, poly_float coefficient,
                                         poly_float resonance, poly_float drive, FilterValues& blends) {
    return futils::hardTanh(tickBasic(audio_in, coefficient, resonance, drive, blends));
}

FORCE_INLINE poly_float DigitalSvf::tickBasic(poly_float audio_in, poly_float coefficient,
                                              poly_float resonance, poly_float drive, FilterValues& blends) {
    poly_float coefficient_squared = poly_mul(coefficient, coefficient);
    poly_float coefficient_0 = poly_div(poly_splat(1.0f), poly_add(poly_add(coefficient_squared, poly_mul(coefficient, resonance)), poly_splat(1.0f)));
    poly_float coefficient_1 = poly_mul(coefficient_0, coefficient);
    poly_float coefficient_2 = poly_mul(coefficient_0, coefficient_squared);
    poly_float in = poly_mul(drive, audio_in);

    poly_float v3 = poly_sub(in, ic2eq_);
    poly_float v1 = poly_mul_add(poly_mul(coefficient_0, ic1eq_), coefficient_1, v3);
    poly_float v2 = poly_mul_add(poly_mul_add(ic2eq_, coefficient_1, ic1eq_), coefficient_2, v3);
    ic1eq_ = poly_sub(poly_mul(v1, poly_splat(2.0f)), ic1eq_);
    ic2eq_ = poly_sub(poly_mul(v2, poly_splat(2.0f)), ic2eq_);

    return poly_mul_add(poly_mul_add(poly_mul(blends.v0, in), blends.v1, v1), blends.v2, v2);
}

FORCE_INLINE poly_float DigitalSvf::tick24(poly_float audio_in, poly_float coefficient,
                                           poly_float resonance, poly_float drive, FilterValues& blends) {
    poly_float coefficient_squared = poly_mul(coefficient, coefficient);
    poly_float pre_coefficient_0 = poly_div(poly_splat(1.0f), poly_add(poly_add(coefficient_squared, coefficient), poly_splat(1.0f)));
    poly_float pre_coefficient_1 = poly_mul(pre_coefficient_0, coefficient);
    poly_float pre_coefficient_2 = poly_mul(pre_coefficient_0, coefficient_squared);

    poly_float in = poly_mul(drive, audio_in);

    poly_float v3_pre = poly_sub(in, ic2eq_pre_);
    poly_float v1_pre = poly_mul_add(poly_mul(pre_coefficient_0, ic1eq_pre_), pre_coefficient_1, v3_pre);
    poly_float v2_pre = poly_mul_add(poly_mul_add(ic2eq_pre_, pre_coefficient_1, ic1eq_pre_), pre_coefficient_2, v3_pre);
    ic1eq_pre_ = poly_sub(poly_mul(v1_pre, poly_splat(2.0f)), ic1eq_pre_);
    ic2eq_pre_ = poly_sub(poly_mul(v2_pre, poly_splat(2.0f)), ic2eq_pre_);
    poly_float out_pre = poly_mul_add(poly_mul_add(poly_mul(blends.v0, in), blends.v1, v1_pre), blends.v2, v2_pre);

    poly_float distort = futils::hardTanh(out_pre);

    return tick(distort, coefficient, resonance, poly_splat(1.0f), blends);
}

FORCE_INLINE poly_float DigitalSvf::tickBasic24(poly_float audio_in, poly_float coefficient,
                                                poly_float resonance, poly_float drive, FilterValues& blends) {
    poly_float coefficient_squared = poly_mul(coefficient, coefficient);
    poly_float pre_coefficient_0 = poly_div(poly_splat(1.0f), poly_add(poly_add(coefficient_squared, coefficient), poly_splat(1.0f)));
    poly_float pre_coefficient_1 = poly_mul(pre_coefficient_0, coefficient);
    poly_float pre_coefficient_2 = poly_mul(pre_coefficient_0, coefficient_squared);

    poly_float v3_pre = poly_sub(audio_in, ic2eq_pre_);
    poly_float v1_pre = poly_mul_add(poly_mul(pre_coefficient_0, ic1eq_pre_), pre_coefficient_1, v3_pre);
    poly_float v2_pre = poly_mul_add(poly_mul_add(ic2eq_pre_, pre_coefficient_1, ic1eq_pre_), pre_coefficient_2, v3_pre);
    ic1eq_pre_ = poly_sub(poly_mul(v1_pre, poly_splat(2.0f)), ic1eq_pre_);
    ic2eq_pre_ = poly_sub(poly_mul(v2_pre, poly_splat(2.0f)), ic2eq_pre_);
    poly_float out_pre = poly_mul_add(poly_mul_add(poly_mul(blends.v0, audio_in), blends.v1, v1_pre), blends.v2, v2_pre);

    return tickBasic(out_pre, coefficient, resonance, drive, blends);
}

FORCE_INLINE poly_float DigitalSvf::tickDual(poly_float audio_in, poly_float coefficient,
                                             poly_float resonance, poly_float drive,
                                             FilterValues& blends1, FilterValues& blends2) {
    poly_float coefficient_squared = poly_mul(coefficient, coefficient);
    poly_float pre_coefficient_0 = poly_div(poly_splat(1.0f), poly_add(poly_add(coefficient_squared, coefficient), poly_splat(1.0f)));
    poly_float pre_coefficient_1 = poly_mul(pre_coefficient_0, coefficient);
    poly_float pre_coefficient_2 = poly_mul(pre_coefficient_0, coefficient_squared);
    poly_float coefficient_0 = poly_div(poly_splat(1.0f), poly_add(poly_add(coefficient_squared, poly_mul(coefficient, resonance)), poly_splat(1.0f)));
    poly_float coefficient_1 = poly_mul(coefficient_0, coefficient);
    poly_float coefficient_2 = poly_mul(coefficient_0, coefficient_squared);

    poly_float in = poly_mul(drive, audio_in);

    poly_float v3_pre = poly_sub(in, ic2eq_pre_);
    poly_float v1_pre = poly_mul_add(poly_mul(pre_coefficient_0, ic1eq_pre_), pre_coefficient_1, v3_pre);
    poly_float v2_pre = poly_mul_add(poly_mul_add(ic2eq_pre_, pre_coefficient_1, ic1eq_pre_), pre_coefficient_2, v3_pre);
    ic1eq_pre_ = poly_sub(poly_mul(v1_pre, poly_splat(2.0f)), ic1eq_pre_);
    ic2eq_pre_ = poly_sub(poly_mul(v2_pre, poly_splat(2.0f)), ic2eq_pre_);
    poly_float out_pre = poly_mul_add(poly_mul_add(poly_mul(blends1.v0, in), blends1.v1, v1_pre), blends1.v2, v2_pre);

    poly_float distort = futils::hardTanh(out_pre);

    poly_float v3 = poly_sub(distort, ic2eq_);
    poly_float v1 = poly_mul_add(poly_mul(coefficient_0, ic1eq_), coefficient_1, v3);
    poly_float v2 = poly_mul_add(poly_mul_add(ic2eq_, coefficient_1, ic1eq_), coefficient_2, v3);
    ic1eq_ = poly_sub(poly_mul(v1, poly_splat(2.0f)), ic1eq_);
    ic2eq_ = poly_sub(poly_mul(v2, poly_splat(2.0f)), ic2eq_);

    return futils::hardTanh(poly_mul_add(poly_mul_add(poly_mul(blends2.v0, distort), blends2.v1, v1), blends2.v2, v2));
}

} // namespace spectral