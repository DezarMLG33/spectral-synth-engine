#pragma once

#include "spectral/effect_chain.h"
#include "spectral/common.h"

namespace spectral {

class ReverbModule : public EffectModuleBase {
public:
    ReverbModule() : EffectModuleBase(EffectType::kReverb, "reverb") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;

    void setDecayTime(float v) { decay_time = clamp(v, 0.1f, 20.0f); }
    void setDamping(float v) { damping = clamp(v, 0.0f, 1.0f); }
    void setPreDelay(float v) { pre_delay = clamp(v, 0.0f, 0.5f); }
    void setWidth(float v) { width = clamp(v, 0.0f, 1.0f); }
    void setDryWet(float v) { dry_wet = clamp(v, 0.0f, 1.0f); }
    void setLowCut(float v) { low_cut = clamp(v, 20.0f, 500.0f); }
    void setHighCut(float v) { high_cut = clamp(v, 1000.0f, 20000.0f); }
    void setFreeze(bool v) { freeze = v; }
    void setModDepth(float v) { mod_depth = clamp(v, 0.0f, 1.0f); }
    void setModRate(float v) { mod_rate = clamp(v, 0.01f, 5.0f); }

private:
    float decay_time = 1.5f, damping = 0.5f, pre_delay = 0.02f;
    float width = 1.0f, dry_wet = 0.3f;
    float low_cut = 100.0f, high_cut = 8000.0f;
    bool freeze = false;
    float mod_depth = 0.1f, mod_rate = 0.5f;

    // FDN (Feedback Delay Network) structure
    struct DelayLine {
        aligned_unique_ptr<poly_float[]> buffer;
        int write_pos = 0;
        int delay_samples = 0;
    };

    // 8 delay lines for FDN
    DelayLine delay_lines[8];

    // Householder matrix for feedback
    float feedback_matrix[8][8];

    // Modulation
    float mod_phase[8] = {0};
    float mod_phase_inc[8] = {0};

    // Tone filters
    float lp_state[8] = {0};
    float hp_state[8] = {0};

    void initFDN(float sample_rate);
    void updateMatrix(float damping_val);
};

} // namespace spectral