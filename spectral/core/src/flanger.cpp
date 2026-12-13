#include "spectral/flanger.h"
#include "spectral/poly_values.h"
#include "spectral/futils.h"
#include "spectral/synth_constants.h"
#include <cmath>

namespace spectral {

void Flanger::processWithInput(const poly_float* audio_in, poly_float* audio_out, poly_float* freq_out, int num_frames) {
    float sample_rate = sample_rate_;

    // LFO frequency (from tempo sync or free-running rate)
    float lfo_freq = getFrequencyHz();

    // Update LFO phase
    float phase_inc = lfo_freq / sample_rate;
    float phase_scalar = phase_[0];
    phase_scalar = mod(phase_scalar + phase_inc);
    phase_ = poly_splat(phase_scalar);

    // Get parameters
    float feedback = feedback_;
    float mod_depth = depth_;
    float center = center_;
    float phase_offset = phase_offset_;

    // Calculate phase for right channel
    float right_offset = (phase_offset * 0.5f);  // Right channel gets half phase offset
    float phase_total = phase_scalar - phase_offset * 0.5f + right_offset;
    phase_total = mod(phase_total);

    // Triangle wave modulation (Vital uses triangle wave for flanger)
    float mod = triangle_wave(phase_total) * 2.0f - 1.0f;
    mod = mod * mod_depth + 1.0f;

    // Calculate delay time
    float delay = 1.0f / futils::midiNoteToFrequency(center);
    delay = (delay - kModulationDelayBuffer) * mod + kModulationDelayBuffer;

    // Convert to frequency for delay line
    float delay_frequency = 1.0f / futils::max(delay, 1.0f / kMaxFrequency);
    delay_frequency_ = poly_splat(delay_frequency);

    // Create Output objects for delay inputs
    static Output freq_output;
    static Output feedback_output;
    static Output wet_output;
    static Output style_output;

    // Resize outputs to 1 frame
    freq_output.resize(1);
    feedback_output.resize(1);
    wet_output.resize(1);
    style_output.resize(1);

    freq_output.data()[0] = delay_frequency_;
    feedback_output.data()[0] = poly_splat(feedback);
    
    // Calculate wet/dry
    float wet = depth_ * 0.5f;  // Depth controls wet level
    wet = futils::clamp(wet, 0.0f, 1.0f);
    wet_output.data()[0] = poly_splat(wet);
    
    // Style: kClampedUnfiltered (matches Vital's flanger)
    style_output.data()[0] = poly_splat(float(Delay<StereoMemory>::kClampedUnfiltered));

    // Set delay line inputs
    delay_->input(Delay<StereoMemory>::kFrequency).source = &freq_output;
    delay_->input(Delay<StereoMemory>::kFeedback).source = &feedback_output;
    delay_->input(Delay<StereoMemory>::kWet).source = &wet_output;
    delay_->input(Delay<StereoMemory>::kStyle).source = &style_output;

    // Process the delay line
    delay_->processWithInput(audio_in, num_frames);

    // Output audio
    for (int i = 0; i < num_frames; ++i) {
        audio_out[i] = delay_->output(0).data()[i];
    }

    // Output frequency for modulation visualization
    for (int i = 0; i < num_frames; ++i) {
        freq_out[i] = delay_frequency_;
    }
}

} // namespace spectral