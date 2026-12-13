#pragma once

#include "spectral/processor.h"
#include "spectral/one_pole_filter.h"
#include "spectral/futils.h"
#include "spectral/synth_constants.h"
#include "spectral/poly_values.h"

namespace spectral {

class Phaser : public Processor {
public:
    static constexpr int kNumInputs = 9;
    static constexpr int kNumOutputs = 2;

    enum {
        kAudio,
        kMix,
        kRate,
        kFeedbackGain,
        kCenter,
        kModDepth,
        kPhaseOffset,
        kBlend,
        kClean,
        kNumInputs
    };

    enum {
        kAudioOutput,
        kCutoffOutput,
        kNumOutputs
    };

    enum {
        kPeakStage = 4,
        kMaxStages = 3 * kPeakStage,
        kMinResonance = 0,
        kMaxResonance = 1,
        kClearRatio = 20
    };

    Phaser() : Processor(kNumInputs, kNumOutputs),
               mix_(poly_zero()),
               mod_depth_(poly_zero()),
               phase_offset_(poly_zero()),
               phase_(poly_zero_int()),
               clean_(true),
               resonance_(poly_zero()),
               drive_(poly_zero()),
               peak1_amount_(poly_zero()),
               peak3_amount_(poly_zero()),
               peak5_amount_(poly_zero()),
               invert_mult_(poly_splat(1.0f)),
               allpass_output_(poly_zero()) {
        for (int i = 0; i < kMaxStages; ++i) {
            stages_[i] = OnePoleFilterT<>();
        }
        remove_lows_stage_ = OnePoleFilterT<>();
        remove_highs_stage_ = OnePoleFilterT<>();
        cutoff_.resize(kMaxBufferSize);
    }

    virtual ~Phaser() = default;

    void setSampleRate(float sr) override {
        Processor::setSampleRate(sr);
    }

    void hardReset() {
        reset(constants::kFullMask);
        mod_depth_ = poly_zero();
        phase_offset_ = poly_zero();
        phase_ = poly_zero_int();
    }

    void process(int num_frames) override {
        if (!input(kAudio).source) return;
        processWithInput(input(kAudio).source->data(), num_frames);
    }

    void processWithInput(const poly_float* audio_in, int num_frames) {
        poly_float* audio_out = output(kAudioOutput).data();
        poly_float* cutoff_out = output(kCutoffOutput).data();

        poly_float tick_delta = input(kRate).source ? input(kRate).source->data()[0][0] * (1.0f / getSampleRate()) : poly_zero();
        poly_int tick_delta_phase = poly_to_int(tick_delta * poly_splat(static_cast<float>(UINT_MAX)));

        float tick_inc = 1.0f / num_frames;
        poly_float phase_spread = phase_offset_ * poly_splat(futils::kStereoSplit);
        poly_int phase_offset = poly_to_int(phase_spread * poly_splat(static_cast<float>(INT_MAX)));

        poly_float end_spread = (input(kPhaseOffset).source ? input(kPhaseOffset).source->data()[0][0] : poly_zero()) * poly_splat(futils::kStereoSplit);
        poly_float delta_spread = (end_spread - phase_spread) * poly_splat(tick_inc);
        poly_int delta_phase_offset = poly_to_int(delta_spread * poly_splat(static_cast<float>(INT_MAX)));

        poly_float current_mod_depth = mod_depth_;
        mod_depth_ = input(kModDepth).source ? input(kModDepth).source->data()[0] : poly_zero();
        poly_float delta_depth = (mod_depth_ - current_mod_depth) * poly_splat(tick_inc);

        const poly_float* center_buffer = input(kCenter).source ? input(kCenter).source->data() : nullptr;

        poly_int current_phase = phase_;
        for (int i = 0; i < num_frames; ++i) {
            phase_offset += delta_phase_offset;
            current_mod_depth += delta_depth;

            poly_int shifted_phase = current_phase + phase_offset;
            poly_mask fold_mask = poly_int::greaterThan(shifted_phase, poly_splat(static_cast<int>(INT_MAX)));
            poly_int folded_phase = poly_mask_load(shifted_phase, poly_neg(shifted_phase), fold_mask);

            poly_float modulation = poly_to_float(folded_phase) * poly_splat(2.0f / INT_MAX) - poly_splat(1.0f);
            poly_float center = center_buffer ? center_buffer[i] : poly_splat(60.0f);
            cutoff_.data()[i] = center + modulation * current_mod_depth;
        }

        processFilter(audio_in, num_frames);

        phase_ += poly_to_int((tick_delta * poly_splat(static_cast<float>(num_frames))) * poly_splat(static_cast<float>(UINT_MAX)));

        poly_float current_mix = mix_;
        mix_ = futils::clamp(input(kMix).source ? input(kMix).source->data()[0] : poly_splat(0.5f), poly_zero(), poly_splat(1.0f));
        poly_float delta_mix = (mix_ - current_mix) * poly_splat(1.0f / num_frames);

        const poly_float* phaser_out = output(0).data();
        for (int i = 0; i < num_frames; ++i) {
            current_mix += delta_mix;
            audio_out[i] = futils::interpolate(audio_in[i], phaser_out[i], current_mix);
        }

        cutoff_out[0] = cutoff_.data()[num_frames - 1];
    }

    void correctToTime(double seconds) {
        poly_float rate = input(kRate).source ? input(kRate).source->data()[0][0] : poly_zero();
        poly_float offset = futils::getCycleOffsetFromSeconds(seconds, rate);
        phase_ = poly_to_int((offset - poly_splat(0.5f)) * poly_splat(static_cast<float>(UINT_MAX)) + poly_splat(static_cast<int>(INT_MAX) / 2));
    }

private:
    // LFO state
    OutputBuffer cutoff_;
    poly_float mix_;
    poly_float mod_depth_;
    poly_float phase_offset_;
    poly_int phase_;

    // Filter state
    bool clean_;
    poly_float resonance_;
    poly_float drive_;
    poly_float peak1_amount_;
    poly_float peak3_amount_;
    poly_float peak5_amount_;
    poly_float invert_mult_;

    OnePoleFilterT<> stages_[kMaxStages];
    OnePoleFilterT<> remove_lows_stage_;
    OnePoleFilterT<> remove_highs_stage_;
    poly_float allpass_output_;

    void reset(poly_mask reset_mask) {
        allpass_output_ = poly_mask_load(allpass_output_, poly_zero(), reset_mask);
        for (int i = 0; i < kMaxStages; ++i)
            stages_[i].reset(reset_mask);
        remove_lows_stage_.reset(reset_mask);
        remove_highs_stage_.reset(reset_mask);
    }

    void setupFilter(const poly_float* midi_cutoff_buffer, int num_frames) {
        poly_float resonance_percent = futils::clamp(
            input(kFeedbackGain).source ? input(kFeedbackGain).source->data()[0][0] : poly_splat(0.5f),
            poly_zero(), poly_splat(1.0f)
        );
        resonance_ = futils::interpolate(poly_splat(kMinResonance), poly_splat(kMaxResonance), resonance_percent);

        poly_float drive_input = input(kFeedbackGain).source ? input(kFeedbackGain).source->data()[0] : poly_splat(0.0f);
        drive_ = poly_mul(poly_add(poly_mul(resonance_, poly_splat(0.5f)), poly_splat(1.0f)), drive_input);

        poly_float blend = input(kBlend).source ? input(kBlend).source->data()[0] : poly_splat(0.0f);
        peak1_amount_ = futils::clamp(poly_sub(poly_splat(1.0f), blend), poly_zero(), poly_splat(1.0f));
        peak5_amount_ = futils::clamp(poly_sub(blend, poly_splat(1.0f)), poly_zero(), poly_splat(1.0f));
        peak3_amount_ = poly_sub(poly_splat(1.0f), poly_add(peak1_amount_, peak5_amount_));

        int style = input(kClean).source ? static_cast<int>(input(kClean).source->data()[0][0]) : 0;
        invert_mult_ = style ? poly_splat(-1.0f) : poly_splat(1.0f);
    }

    template <poly_float(*saturateResonance)(poly_float), poly_float(*saturateInput)(poly_float)>
    void processFilterTemplate(const poly_float* audio_in, int num_frames) {
        poly_float current_resonance = resonance_;
        poly_float current_drive = drive_;
        poly_float current_peak1 = peak1_amount_;
        poly_float current_peak3 = peak3_amount_;
        poly_float current_peak5 = peak5_amount_;

        poly_mask reset_mask = getResetMask(kReset);
        if (reset_mask.anyMask()) {
            reset(reset_mask);
            current_resonance = poly_mask_load(current_resonance, resonance_, reset_mask);
            current_drive = poly_mask_load(current_drive, drive_, reset_mask);
            current_peak1 = poly_mask_load(current_peak1, peak1_amount_, reset_mask);
            current_peak3 = poly_mask_load(current_peak3, peak3_amount_, reset_mask);
            current_peak5 = poly_mask_load(current_peak5, peak5_amount_, reset_mask);
        }

        float tick_increment = 1.0f / num_frames;
        poly_float delta_resonance = poly_mul(poly_sub(resonance_, current_resonance), poly_splat(tick_increment));
        poly_float delta_drive = poly_mul(poly_sub(drive_, current_drive), poly_splat(tick_increment));
        poly_float delta_peak1 = poly_mul(poly_sub(peak1_amount_, current_peak1), poly_splat(tick_increment));
        poly_float delta_peak3 = poly_mul(poly_sub(peak3_amount_, current_peak3), poly_splat(tick_increment));
        poly_float delta_peak5 = poly_mul(poly_sub(peak5_amount_, current_peak5), poly_splat(tick_increment));

        poly_float* audio_out = output(kAudioOutput).data();

        poly_float base_midi = cutoff_.data()[num_frames - 1];
        poly_float base_frequency = futils::midiNoteToFrequency(base_midi) * poly_splat(1.0f / getSampleRate());

        for (int i = 0; i < num_frames; ++i) {
            poly_float midi_delta = poly_sub(cutoff_.data()[i], base_midi);
            poly_float frequency = futils::min(poly_mul(base_frequency, futils::midiOffsetToRatio(midi_delta)), poly_splat(1.0f));
            poly_float coefficient = OnePoleFilterT<>::coefficientLookup(frequency);

            current_resonance = poly_add(current_resonance, delta_resonance);
            current_drive = poly_add(current_drive, delta_drive);
            current_peak1 = poly_add(current_peak1, delta_peak1);
            current_peak3 = poly_add(current_peak3, delta_peak3);
            current_peak5 = poly_add(current_peak5, delta_peak5);

            tick<saturateResonance, saturateInput>(audio_in[i], coefficient, current_resonance, current_drive,
                                                   current_peak1, current_peak3, current_peak5);

            audio_out[i] = poly_mul(poly_add(audio_in[i], poly_mul(invert_mult_, allpass_output_)), poly_splat(0.5f));
        }
    }

    template <poly_float(*saturateResonance)(poly_float), poly_float(*saturateInput)(poly_float)>
    FORCE_INLINE void tick(poly_float audio_in, poly_float coefficient,
                           poly_float resonance, poly_float drive,
                           poly_float peak1, poly_float peak3, poly_float peak5) {
        poly_float filter_state_lows = remove_lows_stage_.tickBasic(allpass_output_,
                                                                   futils::min(poly_mul(coefficient, poly_splat(kClearRatio)), poly_splat(0.9f)));
        poly_float filter_state_highs = remove_highs_stage_.tickBasic(filter_state_lows,
                                                                      poly_mul(coefficient, poly_splat(1.0f / kClearRatio)));
        poly_float filter_state = saturateResonance(poly_mul(resonance, poly_sub(filter_state_lows, filter_state_highs)));

        poly_float filter_input = poly_mulAdd(drive, audio_in, poly_mul(invert_mult_, filter_state));
        poly_float all_pass_input = saturateInput(filter_input);
        poly_float stage_out;

        for (int i = 0; i < kPeakStage; ++i) {
            stage_out = stages_[i].tickBasic(all_pass_input, coefficient);
            all_pass_input = poly_mulAdd(all_pass_input, stage_out, poly_splat(-2.0f));
        }

        poly_float peak1_out = all_pass_input;

        for (int i = kPeakStage; i < 2 * kPeakStage; ++i) {
            stage_out = stages_[i].tickBasic(all_pass_input, coefficient);
            all_pass_input = poly_mulAdd(all_pass_input, stage_out, poly_splat(-2.0f));
        }

        poly_float peak3_out = all_pass_input;

        for (int i = 2 * kPeakStage; i < 3 * kPeakStage; ++i) {
            stage_out = stages_[i].tickBasic(all_pass_input, coefficient);
            all_pass_input = poly_mulAdd(all_pass_input, stage_out, poly_splat(-2.0f));
        }

        poly_float peak5_out = all_pass_input;
        poly_float all_pass_output_1_3 = poly_mulAdd(peak1, peak1_out, poly_mul(peak3, peak3_out));
        allpass_output_ = poly_mulAdd(all_pass_output_1_3, peak5, peak5_out);
    }

    void processFilter(const poly_float* audio_in, int num_frames) {
        setupFilter(cutoff_.data(), num_frames);
        if (clean_)
            processFilterTemplate<futils::tanh, pass>(audio_in, num_frames);
        else
            processFilterTemplate<pass, futils::hardTanh>(audio_in, num_frames);
    }
};

} // namespace spectral