#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"
#include "spectral/synth_constants.h"

namespace spectral {

class SynthFilter {
public:
    virtual ~SynthFilter() = default;

    void setCutoff(float semitones) {
        cutoff_semitones = clamp(semitones, 8.0f, 136.0f);
    }
    void setResonance(float r) {
        resonance = clamp(r, 0.0f, 1.0f);
    }
    void setDrive(float db) {
        drive = dbToGain(clamp(db, 0.0f, 20.0f));
    }
    void setBlend(float b) {
        blend = clamp(b, 0.0f, 2.0f);
    }
    void setKeytrack(float kt) {
        keytrack = clamp(kt, -1.0f, 1.0f);
    }
    void setSampleRate(float sr) { sample_rate = sr; }
    void setOversample(int amt) { oversample = amt; }

    FORCE_INLINE float computeCutoffHz(float midi_note, float mod = 0.0f) const {
        float cutoff = cutoff_semitones + mod;
        cutoff += (midi_note - 69.0f) * keytrack * 100.0f;
        cutoff = clamp(cutoff, 8.0f, 136.0f);
        return 440.0f * std::pow(2.0f, (cutoff - 69.0f) / 12.0f);
    }

    FORCE_INLINE float computeNormalizedFreq(float midi_note, float mod = 0.0f) const {
        float freq = computeCutoffHz(midi_note, mod);
        return freq / (sample_rate * 0.5f);
    }

    virtual float mapResonance(float r) const { return r; }
    virtual void process(const poly_float* input, poly_float* output, int num_frames,
                         float midi_note, float cutoff_mod, float resonance_mod) = 0;
    virtual void reset() = 0;

protected:
    float cutoff_semitones = 60.0f;
    float resonance = 0.5f;
    float drive = 1.0f;
    float blend = 1.0f;
    float keytrack = 0.0f;
    float sample_rate = 44100.0f;
    int oversample = 1;
};

} // namespace spectral