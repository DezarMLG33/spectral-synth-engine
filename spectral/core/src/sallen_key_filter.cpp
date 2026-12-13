#include "spectral/sallen_key_filter.h"
#include "spectral/poly_values.h"
#include "spectral/futils.h"

namespace spectral {

const SallenKeyFilter::CoefficientLookup SallenKeyFilter::coefficient_lookup_(1.0f);

void SallenKeyFilter::hardReset() {
    poly_float reset_mask = poly_splat(1.0f);

    stage1_input_ = poly_zero();

    pre_stage1_.reset();
    pre_stage2_.reset();
    stage1_.reset();
    stage2_.reset();
}

SallenKeyFilter::SallenKeyFilter() {
    hardReset();
}

void SallenKeyFilter::reset() {
    hardReset();
}

void SallenKeyFilter::process(const poly_float* input, poly_float* output, int num_frames,
                              float midi_note, float cutoff_mod, float resonance_mod) {
    // Set up filter state
    filter_state_.midi_cutoff = poly_splat(midi_note + cutoff_semitones + cutoff_mod);
    filter_state_.midi_cutoff_buffer = &filter_state_.midi_cutoff;
    filter_state_.resonance_percent = poly_splat(resonance * resonance_mod);
    filter_state_.drive = poly_splat(drive);
    filter_state_.drive_percent = poly_splat(drive - 1.0f);
    filter_state_.style = style;
    filter_state_.pass_blend = poly_splat(blend);

    // Save current values for interpolation
    poly_float current_resonance = resonance_;
    poly_float current_drive = drive_;
    poly_float current_post_multiply = post_multiply_;
    poly_float current_low = low_pass_amount_;
    poly_float current_band = band_pass_amount_;
    poly_float current_high = high_pass_amount_;

    // Setup filter
    setupFilter(filter_state_);

    // Process based on style
    if (filter_state_.style == k12Db) {
        process12(input, output, num_frames, current_resonance, current_drive, current_post_multiply,
                  current_low, current_band, current_high);
    }
    else if (filter_state_.style == kDualNotchBand) {
        processDual(input, output, num_frames, current_resonance, current_drive, current_post_multiply,
                    current_low, current_high);
    }
    else {
        process24(input, output, num_frames, current_resonance, current_drive, current_post_multiply,
                  current_low, current_band, current_high);
    }
}

void SallenKeyFilter::setupFilter(const FilterState& filter_state) {
    cutoff_ = futils::midiNoteToFrequency(filter_state.midi_cutoff)[0];
    float min_nyquist = sample_rate * kMinNyquistMult;
    cutoff_ = clamp(cutoff_, kMinCutoff, min_nyquist);

    poly_float resonance_percent = futils::clamp(filter_state.resonance_percent, poly_zero(), poly_splat(1.0f));
    resonance_percent = futils::sqrt(resonance_percent);
    resonance_ = futils::interpolate(poly_splat(kMinResonance), poly_splat(kMaxResonance), resonance_percent);
    resonance_ = poly_add(resonance_, poly_mul(filter_state.drive_percent, poly_mul(filter_state.resonance_percent, poly_splat(kDriveResonanceBoost))));

    poly_float blend = futils::clamp(poly_sub(filter_state.pass_blend, poly_splat(1.0f)), poly_splat(-1.0f), poly_splat(1.0f));

    poly_float resonance_scale = poly_add(poly_mul(poly_mul(resonance_percent, resonance_percent), poly_splat(2.0f)), poly_splat(1.0f));
    drive_ = poly_div(filter_state.drive, resonance_scale);

    if (filter_state.style == kDualNotchBand) {
        poly_float t = poly_add(poly_mul(blend, poly_splat(0.5f)), poly_splat(0.5f));
        poly_float drive_t = futils::min(poly_sub(poly_splat(1.0f), blend), poly_splat(1.0f));
        poly_float drive_mult = poly_sub(poly_splat(2.0f), t);
        drive_ = futils::interpolate(filter_state.drive, poly_mul(drive_, drive_mult), drive_t);

        low_pass_amount_ = t;
        band_pass_amount_ = poly_zero();
        high_pass_amount_ = poly_splat(1.0f);
    }
    else if (filter_state.style == kNotchPassSwap) {
        poly_float drive_t = futils::abs(blend);
        drive_ = futils::interpolate(filter_state.drive, drive_, drive_t);

        low_pass_amount_ = futils::min(poly_sub(poly_splat(1.0f), blend), poly_splat(1.0f));
        band_pass_amount_ = poly_zero();
        high_pass_amount_ = futils::min(poly_add(blend, poly_splat(1.0f)), poly_splat(1.0f));
    }
    else if (filter_state.style == kBandPeakNotch) {
        poly_float drive_t = futils::min(poly_sub(poly_splat(1.0f), blend), poly_splat(1.0f));
        drive_ = futils::interpolate(filter_state.drive, drive_, drive_t);

        poly_float drive_inv_t = poly_sub(poly_splat(1.0f), drive_t);
        poly_float mult = futils::sqrt(poly_add(poly_mul(poly_mul(drive_inv_t, drive_inv_t), poly_splat(0.5f)), poly_splat(0.5f)));
        poly_float peak_band_value = futils::max(poly_mul(poly_splat(-1.0f), blend), poly_zero());
        low_pass_amount_ = poly_mul(mult, poly_add(peak_band_value, poly_splat(1.0f)));
        band_pass_amount_ = poly_mul(poly_mul(mult, poly_add(poly_sub(peak_band_value, blend), poly_splat(1.0f))), poly_splat(2.0f));
        high_pass_amount_ = low_pass_amount_;
    }
    else {
        band_pass_amount_ = futils::sqrt(poly_sub(poly_splat(1.0f), poly_mul(blend, blend)));
        poly_float blend_mask = futils::lessThan(blend, poly_zero());
        low_pass_amount_ = poly_and(poly_mul(poly_splat(-1.0f), blend), blend_mask);
        high_pass_amount_ = poly_andnot(blend, blend_mask);
    }

    post_multiply_ = poly_div(poly_splat(1.0f), futils::sqrt(poly_mul(resonance_scale, drive_)));
}

void SallenKeyFilter::process12(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                                poly_float current_resonance, poly_float current_drive, poly_float current_post_multiply,
                                poly_float current_low, poly_float current_band, poly_float current_high) {
    poly_float tick_increment = poly_splat(1.0f / num_samples);
    poly_float delta_resonance = poly_mul(poly_sub(resonance_, current_resonance), tick_increment);
    poly_float delta_drive = poly_mul(poly_sub(drive_, current_drive), tick_increment);
    poly_float delta_post_multiply = poly_mul(poly_sub(post_multiply_, current_post_multiply), tick_increment);
    poly_float delta_low = poly_mul(poly_sub(low_pass_amount_, current_low), tick_increment);
    poly_float delta_band = poly_mul(poly_sub(band_pass_amount_, current_band), tick_increment);
    poly_float delta_high = poly_mul(poly_sub(high_pass_amount_, current_high), tick_increment);

    const CoefficientLookup* coefficient_lookup = getCoefficientLookup();
    const poly_float* midi_cutoff_buffer = filter_state_.midi_cutoff_buffer;
    poly_float base_midi = midi_cutoff_buffer[num_samples - 1];
    poly_float base_frequency = poly_mul(futils::midiNoteToFrequency(base_midi), poly_splat(1.0f / sample_rate));

    for (int i = 0; i < num_samples; ++i) {
        poly_float midi_delta = poly_sub(midi_cutoff_buffer[i], base_midi);
        poly_float frequency = futils::min(poly_mul(base_frequency, futils::midiOffsetToRatio(midi_delta)), poly_splat(1.0f));
        poly_float coefficient = coefficient_lookup->cubicLookup(frequency);
        poly_float coefficient_squared = poly_mul(coefficient, coefficient);
        poly_float coefficient2 = poly_mul(coefficient, poly_splat(2.0f));

        current_resonance = poly_add(current_resonance, delta_resonance);
        current_drive = poly_add(current_drive, delta_drive);
        current_post_multiply = poly_add(current_post_multiply, delta_post_multiply);
        current_low = poly_add(current_low, delta_low);
        current_band = poly_add(current_band, delta_band);
        current_high = poly_add(current_high, delta_high);

        poly_float resonance = tuneResonance(current_resonance, coefficient2);
        poly_float stage1_feedback_mult = poly_sub(poly_sub(coefficient2, coefficient_squared), poly_splat(1.0f));
        poly_float normalizer = poly_div(poly_splat(1.0f), poly_add(poly_mul(resonance, poly_sub(coefficient_squared, coefficient)), poly_splat(1.0f)));
        tick(audio_in[i], coefficient, resonance, stage1_feedback_mult, current_drive, normalizer);

        poly_float stage2_input = stage1_.getCurrentState();

        poly_float low_pass = stage2_.getCurrentState();
        poly_float band_pass = poly_sub(stage2_input, low_pass);
        poly_float high_pass = poly_sub(poly_sub(stage1_input_, stage2_input), band_pass);

        poly_float low = poly_mul(current_low, low_pass);
        poly_float band_low = poly_add(poly_mul(low, current_band), band_pass);
        audio_out[i] = poly_mul(poly_add(poly_mul(band_low, current_high), high_pass), current_post_multiply);
    }
}

void SallenKeyFilter::process24(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                                poly_float current_resonance, poly_float current_drive, poly_float current_post_multiply,
                                poly_float current_low, poly_float current_band, poly_float current_high) {
    poly_float tick_increment = poly_splat(1.0f / num_samples);
    poly_float delta_resonance = poly_mul(poly_sub(resonance_, current_resonance), tick_increment);
    poly_float delta_drive = poly_mul(poly_sub(drive_, current_drive), tick_increment);
    poly_float delta_post_multiply = poly_mul(poly_sub(post_multiply_, current_post_multiply), tick_increment);
    poly_float delta_low = poly_mul(poly_sub(low_pass_amount_, current_low), tick_increment);
    poly_float delta_band = poly_mul(poly_sub(band_pass_amount_, current_band), tick_increment);
    poly_float delta_high = poly_mul(poly_sub(high_pass_amount_, current_high), tick_increment);

    const CoefficientLookup* coefficient_lookup = getCoefficientLookup();
    const poly_float* midi_cutoff_buffer = filter_state_.midi_cutoff_buffer;
    poly_float base_midi = midi_cutoff_buffer[num_samples - 1];
    poly_float base_frequency = poly_mul(futils::midiNoteToFrequency(base_midi), poly_splat(1.0f / sample_rate));

    for (int i = 0; i < num_samples; ++i) {
        poly_float midi_delta = poly_sub(midi_cutoff_buffer[i], base_midi);
        poly_float frequency = futils::min(poly_mul(base_frequency, futils::midiOffsetToRatio(midi_delta)), poly_splat(1.0f));
        poly_float coefficient = coefficient_lookup->cubicLookup(frequency);
        poly_float coefficient_squared = poly_mul(coefficient, coefficient);
        poly_float coefficient2 = poly_mul(coefficient, poly_splat(2.0f));

        current_resonance = poly_add(current_resonance, delta_resonance);
        current_drive = poly_add(current_drive, delta_drive);
        current_post_multiply = poly_add(current_post_multiply, delta_post_multiply);
        current_low = poly_add(current_low, delta_low);
        current_band = poly_add(current_band, delta_band);
        current_high = poly_add(current_high, delta_high);

        poly_float resonance = tuneResonance(current_resonance, coefficient2);
        poly_float stage1_feedback_mult = poly_sub(poly_sub(coefficient2, coefficient_squared), poly_splat(1.0f));
        poly_float pre_normalizer = poly_div(poly_splat(1.0f), poly_add(poly_sub(coefficient_squared, coefficient), poly_splat(1.0f)));
        poly_float normalizer = poly_div(poly_splat(1.0f), poly_add(poly_mul(resonance, poly_sub(coefficient_squared, coefficient)), poly_splat(1.0f)));
        tick24(audio_in[i], coefficient, resonance, stage1_feedback_mult, current_drive,
               pre_normalizer, normalizer, current_low, current_band, current_high);

        poly_float stage2_input = stage1_.getCurrentState();

        poly_float low_pass = stage2_.getCurrentState();
        poly_float band_pass = poly_sub(stage2_input, low_pass);
        poly_float high_pass = poly_sub(poly_sub(stage1_input_, stage2_input), band_pass);

        poly_float low = poly_mul(current_low, low_pass);
        poly_float band_low = poly_add(poly_mul(low, current_band), band_pass);
        audio_out[i] = poly_mul(poly_add(poly_mul(band_low, current_high), high_pass), current_post_multiply);
    }
}

void SallenKeyFilter::processDual(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                                  poly_float current_resonance, poly_float current_drive, poly_float current_post_multiply,
                                  poly_float current_low, poly_float current_high) {
    poly_float tick_increment = poly_splat(1.0f / num_samples);
    poly_float delta_resonance = poly_mul(poly_sub(resonance_, current_resonance), tick_increment);
    poly_float delta_drive = poly_mul(poly_sub(drive_, current_drive), tick_increment);
    poly_float delta_post_multiply = poly_mul(poly_sub(post_multiply_, current_post_multiply), tick_increment);
    poly_float delta_low = poly_mul(poly_sub(low_pass_amount_, current_low), tick_increment);
    poly_float delta_high = poly_mul(poly_sub(high_pass_amount_, current_high), tick_increment);

    const CoefficientLookup* coefficient_lookup = getCoefficientLookup();
    const poly_float* midi_cutoff_buffer = filter_state_.midi_cutoff_buffer;
    poly_float base_midi = midi_cutoff_buffer[num_samples - 1];
    poly_float base_frequency = poly_mul(futils::midiNoteToFrequency(base_midi), poly_splat(1.0f / sample_rate));

    for (int i = 0; i < num_samples; ++i) {
        poly_float midi_delta = poly_sub(midi_cutoff_buffer[i], base_midi);
        poly_float frequency = futils::min(poly_mul(base_frequency, futils::midiOffsetToRatio(midi_delta)), poly_splat(1.0f));
        poly_float coefficient = coefficient_lookup->cubicLookup(frequency);
        poly_float coefficient_squared = poly_mul(coefficient, coefficient);
        poly_float coefficient2 = poly_mul(coefficient, poly_splat(2.0f));

        current_resonance = poly_add(current_resonance, delta_resonance);
        current_drive = poly_add(current_drive, delta_drive);
        current_post_multiply = poly_add(current_post_multiply, delta_post_multiply);
        current_low = poly_add(current_low, delta_low);
        current_high = poly_add(current_high, delta_high);

        poly_float resonance = tuneResonance(current_resonance, coefficient2);
        poly_float stage1_feedback_mult = poly_sub(poly_sub(coefficient2, coefficient_squared), poly_splat(1.0f));
        poly_float pre_normalizer = poly_div(poly_splat(1.0f), poly_add(poly_sub(coefficient_squared, coefficient), poly_splat(1.0f)));
        poly_float normalizer = poly_div(poly_splat(1.0f), poly_add(poly_mul(resonance, poly_sub(coefficient_squared, coefficient)), poly_splat(1.0f)));
        tick24(audio_in[i], coefficient, resonance, stage1_feedback_mult, current_drive,
               pre_normalizer, normalizer, current_low, poly_zero(), current_high);

        poly_float stage2_input = stage1_.getCurrentState();
        poly_float low_pass = stage2_.getCurrentState();
        poly_float high_pass = poly_sub(poly_sub(stage1_input_, stage2_input), poly_sub(stage2_input, low_pass));

        poly_float low = poly_mul(current_high, low_pass);
        audio_out[i] = poly_mul(poly_add(poly_mul(low, current_low), high_pass), current_post_multiply);
    }
}

FORCE_INLINE void SallenKeyFilter::tick24(poly_float audio_in, poly_float coefficient,
                                          poly_float resonance, poly_float stage1_feedback_mult, poly_float drive,
                                          poly_float pre_normalizer, poly_float normalizer,
                                          poly_float low, poly_float band, poly_float high) {
    poly_float mult_stage2 = poly_sub(poly_splat(1.0f), coefficient);
    poly_float feedback = poly_add(poly_mul(stage1_feedback_mult, pre_stage1_.getNextState()),
                                   poly_mul(mult_stage2, pre_stage2_.getNextState()));

    poly_float stage1_input = poly_mul(poly_sub(audio_in, feedback), pre_normalizer);

    poly_float stage1_out = pre_stage1_.tickBasic(stage1_input);
    poly_float stage2_out = pre_stage2_.tickBasic(stage1_out);

    poly_float band_pass_out = poly_sub(stage1_out, stage2_out);
    poly_float high_pass_out = poly_sub(poly_sub(stage1_input, stage1_out), band_pass_out);

    poly_float low_out = poly_mul(low, stage2_out);
    poly_float band_low_out = poly_add(poly_mul(low_out, band), band_pass_out);
    poly_float audio_out = poly_add(poly_mul(band_low_out, high), high_pass_out);

    tick(audio_out, coefficient, resonance, stage1_feedback_mult, drive, normalizer);
}

FORCE_INLINE void SallenKeyFilter::tick(poly_float audio_in, poly_float coefficient, poly_float resonance,
                                        poly_float stage1_feedback_mult, poly_float drive, poly_float normalizer) {
    poly_float mult_stage2 = poly_sub(poly_splat(1.0f), coefficient);
    poly_float feedback = poly_add(poly_mul(stage1_feedback_mult, stage1_.getNextState()),
                                   poly_mul(mult_stage2, stage2_.getNextState()));

    stage1_input_ = futils::tanh(poly_mul(poly_sub(poly_mul(drive, audio_in), poly_mul(resonance, feedback)), normalizer));

    poly_float stage1_out = stage1_.tickBasic(stage1_input_);
    stage2_.tickBasic(stage1_out);
}

} // namespace spectral