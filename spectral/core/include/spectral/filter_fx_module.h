#pragma once

#include "spectral/effect_chain.h"
#include "spectral/digital_svf.h"
#include "spectral/common.h"

namespace spectral {

class FilterFXModule : public EffectModuleBase {
public:
    FilterFXModule() : EffectModuleBase(EffectType::kFilterFx, "filter_fx") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;

    void setModel(FilterModel m) { filter.setFilterModel(m); filter.setStyle(0); }
    void setStyle(int v) { filter.setStyle(static_cast<SvfStyle>(v)); }
    void setCutoff(float v) { filter.setCutoff(v); }
    void setResonance(float v) { filter.setResonance(v); }
    void setDrive(float v) { filter.setDrive(v); }
    void setKeytrack(float v) { filter.setKeytrack(v); }
    void setEnvelopeAmount(float v) { env_amount = clamp(v, -48.0f, 48.0f); }
    void setLFOAmount(float v) { lfo_amount = clamp(v, -48.0f, 48.0f); }
    void setVelocitySensitivity(float v) { vel_sens = clamp(v, 0.0f, 1.0f); }

    void setSampleRate(float sr) override {
        EffectModuleBase::setSampleRate(sr);
        filter.setSampleRate(sr);
    }

    void setOversample(int amt) override {
        EffectModuleBase::setOversample(amt);
        filter.setOversample(amt);
    }

private:
    DigitalSvf filter;
    float env_amount = 0.0f;
    float lfo_amount = 0.0f;
    float vel_sens = 0.0f;
};

} // namespace spectral