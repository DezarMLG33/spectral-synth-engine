#pragma once

#include "spectral/effect_chain.h"
#include "spectral/common.h"

namespace spectral {

class CompressorModule : public EffectModuleBase {
public:
    CompressorModule() : EffectModuleBase(EffectType::kCompressor, "compressor") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;

    void setThreshold(float v) { threshold_db = clamp(v, -60.0f, 0.0f); }
    void setRatio(float v) { ratio = clamp(v, 1.0f, 100.0f); }
    void setAttack(float v) { attack_ms = clamp(v, 0.1f, 100.0f); }
    void setRelease(float v) { release_ms = clamp(v, 1.0f, 1000.0f); }
    void setKnee(float v) { knee_db = clamp(v, 0.0f, 48.0f); }
    void setMakeupGain(float v) { makeup_db = clamp(v, -24.0f, 24.0f); }
    void setSidechain(bool v) { sidechain = v; }

private:
    float threshold_db = -24.0f;
    float ratio = 4.0f;
    float attack_ms = 3.0f;
    float release_ms = 100.0f;
    float knee_db = 6.0f;
    float makeup_db = 0.0f;
    bool sidechain = false;

    float gain_reduction = 0.0f;
    float envelope = 0.0f;
};

} // namespace spectral