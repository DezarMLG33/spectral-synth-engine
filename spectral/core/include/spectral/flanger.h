#pragma once

#include "spectral/processor.h"
#include "spectral/delay.h"
#include "spectral/futils.h"
#include "spectral/synth_constants.h"
#include <memory>

namespace spectral {

class Flanger : public Processor {
public:
    static constexpr float kMaxSemitoneOffset = 24.0f;
    static constexpr float kDelayRange = 0.01f;  // 10 ms
    static constexpr float kCenter = kDelayRange * 0.5f + 0.0005f;
    static constexpr float kModulationDelayBuffer = 0.0005f;  // 0.5 ms
    static constexpr int kMaxSamples = 40000;

    Flanger() : Processor(),
                phase_(poly_zero()),
                delay_frequency_(poly_zero()),
                enabled_(true) {
        delay_ = std::make_unique<StereoDelay>(kMaxSamples);
    }

    void setSampleRate(float sr) override {
        Processor::setSampleRate(sr);
        sample_rate_ = sr;
    }

    void setOversampleAmount(int amt) override {
        Processor::setOversampleAmount(amt);
    }

    void process(int num_frames) override {
        if (!input(0).source) return;
        const poly_float* audio_in = input(0).source->data();
        poly_float* audio_out = output(0).data();
        poly_float* freq_out = output(1).data();

        processWithInput(audio_in, audio_out, freq_out, num_frames);
    }

    int numInputs() const override { return 1; }
    int numOutputs() const override { return 2; }
    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

    // Flanger parameters
    void setRate(float v) { rate_hz_ = futils::clamp(v, 0.01f, 20.0f); }
    void setDepth(float v) { depth_ = futils::clamp(v, 0.0f, 1.0f); }
    void setFeedback(float v) { feedback_ = futils::clamp(v, -0.95f, 0.95f); }
    void setCenter(float v) { center_ = futils::clamp(v, 0.001f, kDelayRange); }
    void setPhaseOffset(float v) { phase_offset_ = futils::clamp(v, 0.0f, 1.0f); }
    void setTempoSync(bool v) { tempo_sync_ = v; }
    void setBpm(float v) { bpm_ = futils::clamp(v, 20.0f, 300.0f); }
    void setSyncDivision(int v) { sync_div_ = futils::clamp(v, 0, 16); }

    void processWithInput(const poly_float* audio_in, poly_float* audio_out, poly_float* freq_out, int num_frames);

    void enable(bool enable) {
        enabled_ = enable;
        if (!enable) {
            delay_->hardReset();
            phase_ = poly_zero();
        }
    }

    bool isEnabled() const { return enabled_; }

    FORCE_INLINE float getSampleRate() const { return sample_rate_; }

private:
    static constexpr int kNumInputs = 1;
    static constexpr float kMaxFrequency = 20000.0f;

    float rate_hz_ = 0.5f;
    float depth_ = 0.5f;
    float feedback_ = 0.0f;
    float center_ = kCenter;
    float phase_offset_ = 0.0f;
    bool tempo_sync_ = false;
    float bpm_ = 120.0f;
    int sync_div_ = 7;
    bool enabled_ = true;
    float sample_rate_ = 44100.0f;

    poly_float phase_ = poly_zero();
    poly_float delay_frequency_ = poly_zero();

    std::unique_ptr<StereoDelay> delay_;

    Input inputs[kNumInputs];
    Output outputs[2];

    FORCE_INLINE float getFrequencyHz() const {
        if (tempo_sync_) {
            static const float divisions[] = {
                4.0f, 3.0f, 2.0f, 1.5f, 1.333f, 1.0f, 0.75f, 0.667f, 0.5f, 0.333f, 0.25f, 0.167f, 0.125f, 0.0833f, 0.0625f, 0.0417f, 0.03125f
            };
            float beat_duration = 60.0f / bpm_;
            return 1.0f / (beat_duration * divisions[sync_div_]);
        }
        return rate_hz_;
    }

    // Fast triangle wave
    static FORCE_INLINE float triangle_wave(float x) {
        x = fmodf(x, 1.0f);
        return 1.0f - 2.0f * std::fabs(x - 0.5f);
    }

    // Fast mod (phase wrapping)
    static FORCE_INLINE float mod(float x) {
        x = fmodf(x, 1.0f);
        return x < 0 ? x + 1.0f : x;
    }
};

} // namespace spectral