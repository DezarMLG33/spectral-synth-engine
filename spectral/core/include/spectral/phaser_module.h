#pragma once

#include "spectral/effect_chain.h"
#include "spectral/common.h"

namespace spectral {

class PhaserModule : public EffectModuleBase {
public:
    PhaserModule() : EffectModuleBase(EffectType::kPhaser, "phaser") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;

    void setRate(float v) { rate = clamp(v, 0.01f, 10.0f); }
    void setDepth(float v) { depth = clamp(v, 0.0f, 1.0f); }
    void setFeedback(float v) { feedback = clamp(v, -0.95f, 0.95f); }
    void setStages(int v) { stages = clamp(v, 2, 12); }
    void setStereo(bool v) { stereo = v; }
    void setSpread(float v) { spread = clamp(v, 0.0f, 1.0f); }

private:
    float rate = 1.0f, depth = 0.5f, feedback = 0.0f;
    int stages = 6;
    bool stereo = true;
    float spread = 0.0f;

    struct APStage {
        poly_float state[4];
        float coeff = 0.0f;
    } ap_stages[12][2];

    float lfo_phase = 0.0f;

    void updateCoefficients(float sample_rate);
};

} // namespace spectral