#include "spectral/synth_lfo.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

SynthLfo::SynthLfo() {
    shape.initTriangle();
    reset();
}

void SynthLfo::reset() {
    phase = 0.0f;
    fade_level = 0.0f;
    delay_counter = 0;
    phase_inc = 0.0f;
}

void SynthLfo::trigger(float midi_note, float velocity) {
    phase = phase_offset;
    fade_level = (fade_time > 0.0f) ? 0.0f : 1.0f;
    fade_inc = (fade_time > 0.0f) ? 1.0f / (fade_time * sample_rate) : 1.0f;
    delay_counter = static_cast<int>(delay_time * sample_rate);
    updateFrequency(midi_note);
}

void SynthLfo::updateFrequency(float midi_note) {
    float freq_hz;

    if (sync == kSeconds) {
        freq_hz = 1.0f / frequency;
    } else {
        float beat_time = 1.0f / beats_per_second;
        int div = tempo;
        float mult = 1.0f;
        if (sync == kTempoDotted) mult = 1.5f;
        else if (sync == kTempoTriplet) mult = 0.6666667f;
        else if (sync == kKeytrackSync) {
            float note_ratio = std::pow(2.0f, (midi_note - 69.0f + keytrack_transpose + keytrack_tune) / 12.0f);
            freq_hz = beats_per_second * note_ratio * 4.0f;
            current_freq = freq_hz;
            phase_inc = freq_hz / sample_rate;
            return;
        }
        freq_hz = (1.0f / (beat_time * div)) * mult;
    }

    current_freq = freq_hz;
    phase_inc = freq_hz / sample_rate;
}

float SynthLfo::process(float midi_note) {
    if (delay_counter > 0) {
        delay_counter--;
        return 0.0f;
    }

    updateFrequency(midi_note);

    float val = shape.getValue(phase);

    if (fade_level < 1.0f) {
        val *= fade_level;
        fade_level = std::min(1.0f, fade_level + fade_inc);
    }

    if (smooth_mode && smooth_time > 0.0f) {
        static float smoothed = 0.0f;
        float smooth_coeff = 1.0f - std::exp(-1.0f / (smooth_time * sample_rate));
        smoothed += (val - smoothed) * smooth_coeff;
        val = smoothed;
    }

    phase += phase_inc;
    if (phase >= 1.0f) phase -= 1.0f;

    return val;
}

void SynthLfo::processAudio(poly_float* output, int num_frames, float midi_note) {
    for (int f = 0; f < num_frames; ++f) {
        output[f] = poly_splat(process(midi_note));
    }
}

} // namespace spectral