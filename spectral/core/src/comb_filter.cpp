#include "spectral/comb_filter.h"
#include "spectral/poly_values.h"
#include "spectral/futils.h"

namespace spectral {

CombFilter::CombFilter(int size) : memory_(std::make_unique<Memory>(size)) {
    feedback_style_ = kComb;
    max_period_ = poly_zero();
    feedback_ = poly_zero();
    scale_ = poly_zero();
    low_gain_ = poly_zero();
    high_gain_ = poly_zero();

    filter_midi_cutoff_ = poly_zero();
    filter2_midi_cutoff_ = poly_zero();

    filter_coefficient_ = poly_zero();
    filter2_coefficient_ = poly_zero();

    feedback_filter_.hardReset();
    feedback_filter2_.hardReset();
}

void CombFilter::reset() {
    poly_float reset_mask = poly_splat(1.0f);

    float max_period = max_period_[0];
    for (int i = 1; i < kPolySize; ++i)
        max_period = futils::max(max_period, max_period_[i]);

    int clear_samples = std::min(memory_->getSize() - 1, ((int)max_period) + 1);
    memory_->clearMemory(clear_samples, reset_mask);

    scale_ = poly_zero();
    low_gain_ = poly_zero();
    high_gain_ = poly_zero();

    feedback_filter_.reset();
    feedback_filter2_.reset();
}

void CombFilter::process(const poly_float* input, poly_float* output, int num_frames,
                         float midi_note, float cutoff_mod, float resonance_mod) {
    // Set up filter state
    filter_state_.midi_cutoff = poly_splat(midi_note + cutoff_semitones + cutoff_mod);
    filter_state_.midi_cutoff_buffer = &filter_state_.midi_cutoff;
    filter_state_.resonance_percent = poly_splat(resonance * resonance_mod);
    filter_state_.drive = poly_splat(drive);
    filter_state_.drive_percent = poly_splat(drive - 1.0f);
    filter_state_.style = filter_style_;
    filter_state_.pass_blend = poly_splat(blend);
    filter_state_.transpose = poly_splat(transpose_);

    // Setup filter
    setupFilter(filter_state_);

    // Process
    processFilter(input, output, num_frames);
}

void CombFilter::setupFilter(const FilterState& filter_state) {
    feedback_style_ = getFeedbackStyle(filter_state.style);
    poly_float resonance = futils::clamp(filter_state.resonance_percent, poly_zero(), poly_splat(1.0f));

    if (feedback_style_ == kComb) {
        feedback_ = futils::interpolate(poly_splat(-kMaxFeedback), poly_splat(kMaxFeedback), resonance);
        feedback_ = poly_div(feedback_, futils::sqrt(poly_add(poly_abs(feedback_), poly_splat(0.00001f))));
        scale_ = poly_sub(poly_mul(poly_mul(feedback_, feedback_), poly_splat(kInputScale)), poly_splat(1.0f));
    }
    else {
        feedback_ = futils::interpolate(poly_zero(), poly_splat(kMaxFeedback), resonance);
        scale_ = poly_div(poly_splat(1.0f), poly_add(feedback_, poly_splat(1.0f)));
    }

    poly_float midi_cutoff = filter_state.midi_cutoff;
    float min_nyquist = getSampleRate() * kMinNyquistMult;

    poly_float blend = filter_state.pass_blend;
    poly_float min_cutoff = poly_sub(midi_cutoff, poly_mul(poly_splat(4.0f), poly_splat(futils::kNotesPerOctave)));

    FilterStyle filter_style = getFilterStyle(filter_state.style);
    if (filter_style == kBandSpread) {
        poly_float midi_blend_transpose = filter_state.transpose;
        poly_float center_midi_cutoff = poly_add(midi_cutoff, midi_blend_transpose);
        poly_float midi_band_range = poly_mul(poly_add(poly_mul(blend, poly_splat(0.5f)) * poly_splat(kBandOctaveRange), poly_splat(kBandOctaveMin)), poly_splat(futils::kNotesPerOctave));

        filter_midi_cutoff_ = poly_add(center_midi_cutoff, midi_band_range);
        filter2_midi_cutoff_ = futils::max(min_cutoff, poly_sub(center_midi_cutoff, midi_band_range));
        float filter1_cutoff = futils::midiNoteToFrequency(filter_midi_cutoff_)[0];
        float filter2_cutoff = futils::midiNoteToFrequency(filter2_midi_cutoff_)[0];

        filter1_cutoff = futils::clamp(filter1_cutoff, 1.0f, getSampleRate() / 2.1f);
        filter2_cutoff = futils::clamp(filter2_cutoff, 1.0f, getSampleRate() / 2.1f);
        filter_midi_cutoff_ = futils::frequencyToMidiNote(poly_splat(filter1_cutoff));
        filter2_midi_cutoff_ = futils::frequencyToMidiNote(poly_splat(filter2_cutoff));

        filter_coefficient_ = poly_splat(OnePoleFilterT<>::computeCoefficient(filter1_cutoff, getSampleRate()));
        filter2_coefficient_ = poly_splat(OnePoleFilterT<>::computeCoefficient(filter2_cutoff, getSampleRate()));
    }
    else {
        low_gain_ = getLowGain(blend);
        high_gain_ = getHighGain(blend);

        poly_float midi_blend_transpose = filter_state.transpose;
        filter_midi_cutoff_ = poly_add(midi_cutoff, midi_blend_transpose);
        filter2_midi_cutoff_ = min_cutoff;

        float filter_cutoff = futils::midiNoteToFrequency(filter_midi_cutoff_)[0];
        float filter2_cutoff = futils::midiNoteToFrequency(filter2_midi_cutoff_)[0];
        filter_cutoff = futils::clamp(filter_cutoff, 1.0f, getSampleRate() / 2.1f);
        filter2_cutoff = futils::clamp(filter2_cutoff, 1.0f, getSampleRate() / 2.1f);

        filter_coefficient_ = poly_splat(OnePoleFilterT<>::computeCoefficient(filter_cutoff, getSampleRate()));
        filter2_coefficient_ = poly_splat(OnePoleFilterT<>::computeCoefficient(filter2_cutoff, getSampleRate()));
    }
}

void CombFilter::processFilter(const poly_float* input, poly_float* output, int num_samples) {
    poly_float current_feedback = feedback_;
    poly_float current_filter_coefficient = filter_coefficient_;
    poly_float current_filter2_coefficient = filter2_coefficient_;
    poly_float current_scale = scale_;
    poly_float current_low_gain = low_gain_;
    poly_float current_high_gain = high_gain_;

    setupFilter(filter_state_);

    poly_float min_midi_cutoff = futils::min(filter_state_.midi_cutoff_buffer[0],
                                              filter_state_.midi_cutoff_buffer[num_samples - 1]);
    poly_float min_frequency = futils::midiNoteToFrequency(min_midi_cutoff);
    float min_nyquist = getSampleRate() * kMinNyquistMult;
    max_period_ = poly_div(poly_splat(getSampleRate()), futils::clamp(min_frequency, poly_splat(1.0f), poly_splat(min_nyquist)));
    poly_float min_period = poly_splat(kMinPeriod);
    if (feedback_style_ == kNegativeFlange)
        min_period = poly_mul(min_period, poly_splat(2.0f));
    max_period_ = futils::clamp(max_period_, min_period, poly_sub(poly_splat(memory_->getMaxPeriod()), poly_splat(5.0f)));

    poly_float reset_mask = poly_splat(1.0f);
    if (reset_mask[0] != 0.0f) {
        reset();

        current_feedback = futils::maskLoad(current_feedback, feedback_, reset_mask);
        current_filter_coefficient = futils::maskLoad(current_filter_coefficient, filter_coefficient_, reset_mask);
        current_filter2_coefficient = futils::maskLoad(current_filter2_coefficient, filter2_coefficient_, reset_mask);
        current_scale = futils::maskLoad(current_scale, scale_, reset_mask);
        current_low_gain = futils::maskLoad(current_low_gain, low_gain_, reset_mask);
        current_high_gain = futils::maskLoad(current_high_gain, high_gain_, reset_mask);
    }

    const poly_float* audio_in = input;
    poly_float* audio_out = output;

    poly_float tick_increment = poly_splat(1.0f / num_samples);
    poly_float delta_feedback = poly_mul(poly_sub(feedback_, current_feedback), tick_increment);
    poly_float delta_coefficient = poly_mul(poly_sub(filter_coefficient_, current_filter_coefficient), tick_increment);
    poly_float delta_scale = poly_mul(poly_sub(scale_, current_scale), tick_increment);
    poly_float delta_coefficient2 = poly_mul(poly_sub(filter2_coefficient_, current_filter2_coefficient), tick_increment);
    poly_float delta_low_gain = poly_mul(poly_sub(low_gain_, current_low_gain), tick_increment);
    poly_float delta_high_gain = poly_mul(poly_sub(high_gain_, current_high_gain), tick_increment);

    const poly_float* midi_cutoff_buffer = filter_state_.midi_cutoff_buffer;
    poly_float base_midi = midi_cutoff_buffer[num_samples - 1];
    poly_float base_frequency = futils::midiNoteToFrequency(base_midi);

    float sample_rate = getSampleRate();
    poly_float max_period = poly_sub(poly_splat(memory_->getMaxPeriod()), poly_splat(5.0f));
    Memory* memory = memory_.get();

    for (int i = 0; i < num_samples; ++i) {
        poly_float midi_offset = poly_sub(midi_cutoff_buffer[i], base_midi);
        poly_float frequency = poly_mul(base_frequency, futils::midiOffsetToRatio(midi_offset));
        poly_float period = poly_div(poly_splat(sample_rate), frequency);
        period = futils::clamp(period, min_period, max_period);

        current_feedback = poly_add(current_feedback, delta_feedback);
        current_filter_coefficient = poly_add(current_filter_coefficient, delta_coefficient);
        current_filter2_coefficient = poly_add(current_filter2_coefficient, delta_coefficient2);
        current_scale = poly_add(current_scale, delta_scale);
        current_low_gain = poly_add(current_low_gain, delta_low_gain);
        current_high_gain = poly_add(current_high_gain, delta_high_gain);

        // Process based on feedback style
        if (feedback_style_ == kComb) {
            // tickComb
            poly_float read = memory->get(period);
            poly_float combine = futils::mulAdd(poly_mul(current_scale, audio_in[i]), read, current_feedback);

            poly_float low_output = feedback_filter_.tickBasic(combine);
            poly_float high_output = combine - low_output;
            poly_float stage1_output = futils::mulAdd(poly_mul(current_low_gain, low_output), current_high_gain, high_output);
            poly_float stage2_output = feedback_filter2_.tickBasic(stage1_output);
            poly_float result = stage1_output - stage2_output;
            memory->push(futils::hardTanh(result));

            audio_out[i] = result;
        }
        else if (feedback_style_ == kPositiveFlange) {
            // tickPositiveFlange
            poly_float read = memory->get(period);
            poly_float low_output = feedback_filter_.tickBasic(read);
            poly_float high_output = read - low_output;
            poly_float stage1_output = futils::mulAdd(poly_mul(current_low_gain, low_output), current_high_gain, high_output);
            poly_float stage2_output = feedback_filter2_.tickBasic(stage1_output);
            poly_float filter_output = stage1_output - stage2_output;

            poly_float scaled_input = poly_mul(audio_in[i], poly_splat(kFlangeScale));
            memory->push(poly_add(scaled_input, futils::hardTanh(poly_mul(filter_output, current_feedback))));

            audio_out[i] = poly_add(poly_mul(scaled_input, current_scale), filter_output);
        }
        else if (feedback_style_ == kNegativeFlange) {
            // tickNegativeFlange
            poly_float read = memory->get(poly_mul(period, poly_splat(0.5f)));
            poly_float low_output = feedback_filter_.tickBasic(read);
            poly_float high_output = read - low_output;
            poly_float stage1_output = futils::mulAdd(poly_mul(current_low_gain, low_output), current_high_gain, high_output);
            poly_float stage2_output = feedback_filter2_.tickBasic(stage1_output);
            poly_float filter_output = stage1_output - stage2_output;

            poly_float scaled_input = poly_mul(audio_in[i], poly_splat(kFlangeScale));
            memory->push(poly_sub(scaled_input, futils::hardTanh(poly_mul(filter_output, current_feedback))));

            audio_out[i] = poly_sub(poly_mul(scaled_input, current_scale), filter_output);
        }
    }
}

} // namespace spectral