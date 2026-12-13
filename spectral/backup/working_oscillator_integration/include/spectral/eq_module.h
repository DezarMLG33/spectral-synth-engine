#pragma once

#include "spectral/effect_chain.h"
#include "spectral/digital_svf.h"
#include "spectral/common.h"

namespace spectral {

class EQModule : public EffectModuleBase {
public:
    EQModule() : EffectModuleBase(EffectType::kEq, "eq") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;

    void setLowGain(float v) { low_gain_db = clamp(v, -24.0f, 24.0f); }
    void setLowFreq(float v) { low_freq = clamp(v, 20.0f, 500.0f); }
    void setLowType(int v) { low_type = clamp(v, 0, 1); }

    void setMidGain(float v) { mid_gain_db = clamp(v, -24.0f, 24.0f); }
    void setMidFreq(float v) { mid_freq = clamp(v, 200.0f, 8000.0f); }
    void setMidQ(float v) { mid_q = clamp(v, 0.1f, 10.0f); }

    void setHighGain(float v) { high_gain_db = clamp(v, -24.0f, 24.0f); }
    void setHighFreq(float v) { high_freq = clamp(v, 1000.0f, 20000.0f); }
    void setHighType(int v) { high_type = clamp(v, 0, 1); }

    void setSampleRate(float sr) override {
        EffectModuleBase::setSampleRate(sr);
        low_band.setSampleRate(sr);
        mid_band.setSampleRate(sr);
        high_band.setSampleRate(sr);
    }

    void setOversample(int amt) override {
        EffectModuleBase::setOversample(amt);
        low_band.setOversample(amt);
        mid_band.setOversample(amt);
        high_band.setOversample(amt);
    }

private:
    float low_gain_db = 0.0f, low_freq = 100.0f; int low_type = 0;
    float mid_gain_db = 0.0f, mid_freq = 1000.0f, mid_q = 1.0f;
    float high_gain_db = 0.0f, high_freq = 5000.0f; int high_type = 0;

    DigitalSvf low_band, mid_band, high_band;
};

} // namespace spectral