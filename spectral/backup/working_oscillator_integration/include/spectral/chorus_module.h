#pragma once

#include "spectral/effect_chain.h"
#include "spectral/common.h"

namespace spectral {

class ChorusModule : public EffectModuleBase {
public:
    ChorusModule() : EffectModuleBase(EffectType::kChorus, "chorus") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;

    void setRate(float v) { rate = clamp(v, 0.01f, 10.0f); }
    void setDepth(float v) { depth = clamp(v, 0.0f, 1.0f); }
    void setFeedback(float v) { feedback = clamp(v, -0.95f, 0.95f); }
    void setVoices(int v) { voices = clamp(v, 1, 8); }
    void setStereo(bool v) { stereo = v; }

private:
    float rate = 1.0f, depth = 0.5f, feedback = 0.0f;
    int voices = 4;
    bool stereo = true;

    struct DelayLine {
        aligned_unique_ptr<poly_float[]> buffer;
        int write_pos = 0;
        float delay_base = 0.0f;
        float delay_mod = 0.0f;
        float lfo_phase = 0.0f;
        int max_delay = 0;
    } delays[8];

    void initDelays(float sample_rate);
};

} // namespace spectral