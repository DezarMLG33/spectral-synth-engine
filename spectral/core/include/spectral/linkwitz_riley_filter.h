#pragma once

#include "spectral/processor.h"
#include "spectral/futils.h"
#include "spectral/poly_values.h"

namespace spectral {

class LinkwitzRileyFilter : public Processor {
public:
    enum {
        kAudio,
        kNumInputs
    };

    enum {
        kAudioLow,
        kAudioHigh,
        kNumOutputs
    };

    LinkwitzRileyFilter(float cutoff = 1000.0f);
    ~LinkwitzRileyFilter() override = default;

    void setSampleRate(float sr) override {
        Processor::setSampleRate(sr);
        sample_rate_ = sr;
    }
    void setOversampleAmount(int amt) override {
        Processor::setOversampleAmount(amt);
    }
    void process(int num_samples) override;
    void reset(poly_float reset_mask);

    int numInputs() const override { return kNumInputs; }
    int numOutputs() const override { return kNumOutputs; }
    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

private:
    float cutoff_ = 1000.0f;
    float sample_rate_ = 44100.0f;

    poly_float past_in_1_[2][2];
    poly_float past_in_2_[2][2];
    poly_float past_out_1_[2][2];
    poly_float past_out_2_[2][2];

    Input inputs[kNumInputs];
    Output outputs[kNumOutputs];
};

} // namespace spectral