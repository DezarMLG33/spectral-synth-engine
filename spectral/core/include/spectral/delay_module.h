#pragma once

#include "spectral/effect_chain.h"
#include "spectral/common.h"
#include <vector>

namespace spectral {

class DelayModule : public EffectModuleBase {
public:
    DelayModule() : EffectModuleBase(EffectType::kDelay, "delay") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;

    void setTime(float v) { delay_time = clamp(v, 0.001f, 4.0f); }
    void setFeedback(float v) { feedback = clamp(v, -0.95f, 0.95f); }
    void setStyle(int v) { style = clamp(v, 0, 3); }
    void setStereo(bool v) { stereo = v; }
    void setLowCut(float v) { low_cut = clamp(v, 20.0f, 1000.0f); }
    void setHighCut(float v) { high_cut = clamp(v, 1000.0f, 20000.0f); }
    void setTempoSync(bool v) { tempo_sync = v; }
    void setTempoDivision(int v) { tempo_div = clamp(v, 0, 16); }
    void setBpm(float v) { bpm = clamp(v, 20.0f, 300.0f); }

private:
    float delay_time = 0.5f;
    float feedback = 0.3f;
    int style = 0; // 0=normal, 1=ping-pong, 2=stereo, 3=reverse
    bool stereo = true;
    float low_cut = 100.0f;
    float high_cut = 8000.0f;
    bool tempo_sync = false;
    int tempo_div = 7; // 1/4 note
    float bpm = 120.0f;

    struct DelayLine {
        std::vector<float> buffer;
        int write_pos = 0;
        int read_pos = 0;
        int max_delay = 0;
    } delay_l, delay_r;

    void initDelays(float sample_rate);
};

} // namespace spectral