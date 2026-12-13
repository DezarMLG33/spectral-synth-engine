#pragma once

#include "spectral/effect_chain.h"
#include "spectral/common.h"

namespace spectral {

class DistortionModule : public EffectModuleBase {
public:
    DistortionModule() : EffectModuleBase(EffectType::kDistortion, "distortion") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;

    void setType(int v) { type = clamp(v, 0, 7); }
    void setDrive(float v) { drive = clamp(v, 0.0f, 48.0f); }
    void setTone(float v) { tone = clamp(v, 0.0f, 1.0f); }
    void setOutputGain(float v) { output_gain = clamp(v, -24.0f, 24.0f); }
    void setMix(float v) { mix = clamp(v, 0.0f, 1.0f); }

private:
    int type = 0; // 0=soft, 1=hard, 2=tube, 3=tape, 4=fold, 5=rectify, 6=bitcrush, 7=sample_rate
    float drive = 6.0f;
    float tone = 0.5f;
    float output_gain = 0.0f;
    float mix = 1.0f;

    float last_sample[4] = {0};
};

} // namespace spectral