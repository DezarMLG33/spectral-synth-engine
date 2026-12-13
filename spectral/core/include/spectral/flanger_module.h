#pragma once

#include "spectral/effect_chain.h"
#include "spectral/common.h"

namespace spectral {

class FlangerModule : public EffectModuleBase {
public:
    FlangerModule() : EffectModuleBase(EffectType::kFlanger, "flanger") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;

    void setRate(float v) { rate = clamp(v, 0.01f, 10.0f); }
    void setDepth(float v) { depth = clamp(v, 0.0f, 1.0f); }
    void setFeedback(float v) { feedback = clamp(v, -0.95f, 0.95f); }
    void setStereo(bool v) { stereo = v; }
    void setPhase(float v) { phase = clamp(v, 0.0f, 1.0f); }

private:
    float rate = 0.5f, depth = 0.5f, feedback = 0.0f;
    bool stereo = true;
    float phase = 0.0f;

    struct DelayLine {
        aligned_unique_ptr<poly_float[]> buffer;
        int write_pos = 0;
        float lfo_phase = 0.0f;
        int max_delay = 0;
    } delays[2];

    void initDelays(float sample_rate);
};

} // namespace spectral