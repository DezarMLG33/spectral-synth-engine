#pragma once

#include "spectral/processor.h"
#include "spectral/memory.h"
#include "spectral/one_pole_filter.h"
#include "spectral/futils.h"
#include "spectral/synth_constants.h"
#include <array>
#include <memory>

namespace spectral {

class Chorus : public Processor {
public:
    static constexpr int kMaxVoices = 4;
    static constexpr float kMaxModulation = 0.03f;
    static constexpr float kMaxDelay = 0.08f;

    Chorus() : 
               phase_(poly_zero()), wet_(poly_zero()), dry_(poly_zero()),
               sample_rate_(44100.0f), last_num_voices_(0) {
        for (int i = 0; i < kMaxVoices; ++i) {
            delays_[i] = std::make_unique<Memory>(0);
        }
    }

    void setSampleRate(float sr) override {
        Processor::setSampleRate(sr);
        sample_rate_ = sr;
        int max_samples = static_cast<int>(kMaxDelay * sr) + 1;
        for (int i = 0; i < kMaxVoices; ++i) {
            delays_[i]->resize(max_samples);
        }
    }

    void setOversampleAmount(int amt) override {
        Processor::setOversampleAmount(amt);
    }

    void process(int num_frames) override {
        if (!input(0).source) return;
        const poly_float* in = input(0).source->data();
        poly_float* out = output(0).data();
        processEffect(in, out, num_frames);
    }

    int numInputs() const override { return 1; }
    int numOutputs() const override { return 1; }
    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

    void setRate(float v) { rate_hz_ = futils::clamp(v, 0.01f, 20.0f); }
    void setDepth(float v) { depth_ = futils::clamp(v, 0.0f, 1.0f); }
    void setFeedback(float v) { feedback_ = futils::clamp(v, -0.95f, 0.95f); }
    void setVoices(int v) { voices_ = futils::clamp(v, 1, kMaxVoices); }
    void setDelay1(float v) { delay1_ = futils::clamp(v, 0.001f, kMaxDelay); }
    void setDelay2(float v) { delay2_ = futils::clamp(v, 0.001f, kMaxDelay); }
    void setCutoff(float v) { cutoff_ = futils::clamp(v, 20.0f, 20000.0f); }
    void setSpread(float v) { spread_ = futils::clamp(v, 0.0f, 1.0f); }
    void setTempoSync(bool v) { tempo_sync_ = v; }
    void setBpm(float v) { bpm_ = futils::clamp(v, 20.0f, 300.0f); }
    void setSyncDivision(int v) { sync_div_ = futils::clamp(v, 0, 16); }

    void processEffect(const poly_float* input, poly_float* output, int num_frames);

    void enable(bool enable) {
        enabled_ = enable;
        if (enable) {
            wet_ = poly_zero();
            dry_ = poly_zero();
            phase_ = poly_zero();
            for (int i = 0; i < kMaxVoices; ++i) {
                delays_[i]->hardReset();
                feedback_filters_[i].reset();
            }
        }
    }

    bool isEnabled() const { return enabled_; }

    FORCE_INLINE float getSampleRate() const { return sample_rate_; }

private:
    static constexpr int kNumInputs = 1;

    float sample_rate_ = 44100.0f;
    float rate_hz_ = 1.0f;
    float depth_ = 0.5f;
    float feedback_ = 0.0f;
    int voices_ = 4;
    float delay1_ = 0.01f;
    float delay2_ = 0.02f;
    float cutoff_ = 8000.0f;
    float spread_ = 0.5f;
    bool tempo_sync_ = false;
    float bpm_ = 120.0f;
    int sync_div_ = 7;
    bool enabled_ = true;

    poly_float phase_ = poly_zero();
    poly_float wet_ = poly_zero();
    poly_float dry_ = poly_zero();

    std::unique_ptr<Memory> delays_[kMaxVoices];
    OnePoleFilterT<> feedback_filters_[kMaxVoices];
    float delay_frequencies_[kMaxVoices] = {0};
    int last_num_voices_ = 0;

    FORCE_INLINE float getDelayTimeHz() const {
        if (tempo_sync_) {
            static const float divisions[] = {
                4.0f, 3.0f, 2.0f, 1.5f, 1.333f, 1.0f, 0.75f, 0.667f, 0.5f, 0.333f, 0.25f, 0.167f, 0.125f, 0.0833f, 0.0625f, 0.0417f, 0.03125f
            };
            float beat_duration = 60.0f / bpm_;
            return 1.0f / (beat_duration * divisions[sync_div_]);
        }
        return rate_hz_;
    }

    Input inputs[kNumInputs];
    Output outputs[1];
};

} // namespace spectral