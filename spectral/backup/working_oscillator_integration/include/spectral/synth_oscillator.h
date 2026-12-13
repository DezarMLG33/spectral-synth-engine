#pragma once

#include "spectral/wavetable.h"
#include "spectral/synth_constants.h"
#include "spectral/poly_values.h"
#include "spectral/processor.h"
#include <array>
#include <vector>

namespace spectral {

class SynthOscillator : public Processor {
public:
    enum InputPort {
        kPitch      = 0,
        kPhase      = 1,
        kDistPhase  = 2,
        kLevel      = 3,
        kPan        = 4,
        kNumInputs
    };

    enum OutputPort {
        kAudioOut   = 0,
        kPhaseOut   = 1,
        kFreqOut    = 2,
        kNumOutputs
    };

    SynthOscillator();
    ~SynthOscillator() override;

    void setWavetable(Wavetable* wt) { wavetable = wt; }
    void setSampleRate(float sr) override;
    void setOversampleAmount(int amt) override;

    void setTranspose(float semitones) { transpose = semitones; }
    void setTune(float cents) { tune = cents / 100.0f; }
    void setUnisonVoices(int v) { unison_voices = clamp(v, 1, kMaxUnison); }
    void setUnisonDetune(float d) { unison_detune = clamp(d, 0.0f, 10.0f); }
    void setUnisonBlend(float b) { unison_blend = clamp(b, 0.0f, 1.0f); }
    void setDetunePower(float p) { detune_power = clamp(p, -5.0f, 5.0f); }
    void setDetuneRange(float r) { detune_range = clamp(r, 0.0f, 48.0f); }
    void setLevel(float l) { level = clamp(l, 0.0f, 1.0f); }
    void setPan(float p) { pan = clamp(p, -1.0f, 1.0f); }
    void setStackStyle(UnisonStackType s) { stack_style = s; }
    void setPhase(float p) { phase_offset = wrapPhase(p); }
    void setDistortionPhase(float p) { distortion_phase = wrapPhase(p); }
    void setRandomPhase(float p) { random_phase = clamp(p, 0.0f, 1.0f); }
    void setSmoothInterpolation(bool on) { smooth_interp = on; }
    void setSpectralUnison(bool on) { spectral_unison = on; }
    void setWaveFrame(float wf) { wave_frame = clamp(wf, 0.0f, 256.0f); }
    void setFrameSpread(float s) { frame_spread = clamp(s, -128.0f, 128.0f); }
    void setStereoSpread(float s) { stereo_spread = clamp(s, 0.0f, 1.0f); }
    void setDistortionType(OscDistortionType t) { distortion_type = t; }
    void setDistortionAmount(float a) { distortion_amount = clamp(a, 0.0f, 1.0f); }
    void setDistortionSpread(float s) { distortion_spread = clamp(s, -0.5f, 0.5f); }
    void setSpectralMorphType(SpectralMorphType t) { spectral_morph_type = t; }
    void setSpectralMorphAmount(float a) { spectral_morph_amount = clamp(a, 0.0f, 1.0f); }
    void setSpectralMorphSpread(float s) { spectral_morph_spread = clamp(s, -0.5f, 0.5f); }
    void setOn(bool on) { active = on; }

    int numInputs() const override { return kNumInputs; }
    int numOutputs() const override { return kNumOutputs; }
    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

    void process(int num_frames) override;

    void resetPhase();

private:
    struct UnisonVoice {
        float phase = 0.0f;
        float phase_inc = 0.0f;
        float detune = 0.0f;
        float pan = 0.0f;
        float level = 1.0f;
        int   stack_offset = 0;
    };

    Wavetable* wavetable = nullptr;

    float sample_rate = 44100.0f;
    int   oversample  = 1;

    float transpose = 0.0f;
    float tune = 0.0f;

    int unison_voices = 1;
    float unison_detune = 0.5f;
    float unison_blend = 0.8f;
    float detune_power = 1.5f;
    float detune_range = 2.0f;
    UnisonStackType stack_style = UnisonStackType::kUnison;

    float phase_offset = 0.0f;
    float distortion_phase = 0.5f;
    float random_phase = 1.0f;

    float level = 0.70710678119f;
    float pan = 0.0f;
    float stereo_spread = 1.0f;

    float wave_frame = 0.0f;
    float frame_spread = 0.0f;
    bool smooth_interp = false;
    bool spectral_unison = true;

    OscDistortionType distortion_type = OscDistortionType::kNoDistortion;
    float distortion_amount = 0.5f;
    float distortion_spread = 0.0f;

    SpectralMorphType spectral_morph_type = SpectralMorphType::kNoMorph;
    float spectral_morph_amount = 0.5f;
    float spectral_morph_spread = 0.0f;

    bool active = false;

    UnisonVoice voices[kMaxUnison];
    float phase_accum[kMaxUnison];
    float phase_inc_base[kMaxUnison];

    bool frame_fade_active = false;
    int  fade_from = 0, fade_to = 0;
    int  fade_frames_left = 0;
    float fade_pos = 0.0f, fade_inc = 0.0f;

    Input inputs[kNumInputs];
    Output outputs[kNumOutputs];

    void updateUnisonVoices();
    void computePhaseIncrements(float base_pitch);
    float distortPhase(float phase, float amount, float spread, OscDistortionType type) const;
    void applySpectralMorph(float* out_amps, float frame_a, float frame_b, float t) const;
    void processFrameFade(int num_frames);
};

} // namespace spectral