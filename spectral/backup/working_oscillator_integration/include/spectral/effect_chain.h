#pragma once

#include "spectral/synth_module.h"
#include "spectral/synth_constants.h"
#include "spectral/digital_svf.h"
#include "spectral/compressor.h"
#include "spectral/delay.h"
#include "spectral/distortion.h"
#include "spectral/reverb.h"
#include "spectral/chorus.h"
#include "spectral/flanger.h"
#include "spectral/phaser.h"
#include <array>
#include <memory>
#include <vector>

namespace spectral {

class EffectModuleBase : public SynthModule {
public:
    EffectModuleBase(EffectType type, const std::string& name);
    ~EffectModuleBase() override = default;

    EffectType getType() const { return type_; }
    const std::string& getName() const { return name_; }

    void setOn(bool v) { on = v; }
    void setMix(float v) { mix = clamp(v, 0.0f, 1.0f); }

    virtual void processEffect(const poly_float* input, poly_float* output, int num_frames) = 0;

    void process(int num_frames) override {
        if (!on) {
            if (inputs[0].source) {
                for (int f = 0; f < num_frames; ++f) outputs[0].data()[f] = inputs[0].source->data()[f];
            }
            return;
        }

        poly_float* in = inputs[0].source ? inputs[0].source->data() : nullptr;
        poly_float* out = outputs[0].data();

        if (in) {
            processEffect(in, out, num_frames);
        } else {
            for (int f = 0; f < num_frames; ++f) out[f] = poly_zero();
        }
    }

    int numInputs() const override { return 1; }
    int numOutputs() const override { return 1; }
    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

protected:
    EffectType type_;
    std::string name_;
    bool on = false;
    float mix = 1.0f;
};

class ChorusModule : public EffectModuleBase {
public:
    ChorusModule() : EffectModuleBase(EffectType::kChorus, "chorus") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;
    void setRate(float v) { rate = v; }
    void setDepth(float v) { depth = v; }
    void setFeedback(float v) { feedback = v; }
    void setVoices(int v) { voices = v; }
private:
    float rate = 1.0f, depth = 0.5f, feedback = 0.0f;
    int voices = 4;
};

class CompressorModule : public EffectModuleBase {
public:
    CompressorModule() : EffectModuleBase(EffectType::kCompressor, "compressor") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;
};

class DelayModule : public EffectModuleBase {
public:
    DelayModule() : EffectModuleBase(EffectType::kDelay, "delay") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;
    void setTime(float v) { delay_time = v; }
    void setFeedback(float v) { feedback = v; }
    void setStyle(int v) { style = v; }
private:
    float delay_time = 0.5f, feedback = 0.3f;
    int style = 0;
};

class DistortionModule : public EffectModuleBase {
public:
    DistortionModule() : EffectModuleBase(EffectType::kDistortion, "distortion") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;
    void setType(int v) { type = v; }
    void setDrive(float v) { drive = v; }
private:
    int type = 0;
    float drive = 0.0f;
};

class EQModule : public EffectModuleBase {
public:
    EQModule() : EffectModuleBase(EffectType::kEq, "eq") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;
private:
    DigitalSvf low_band, mid_band, high_band;
};

class FlangerModule : public EffectModuleBase {
public:
    FlangerModule() : EffectModuleBase(EffectType::kFlanger, "flanger") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;
};

class PhaserModule : public EffectModuleBase {
public:
    PhaserModule() : EffectModuleBase(EffectType::kPhaser, "phaser") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;
};

class ReverbModule : public EffectModuleBase {
public:
    ReverbModule() : EffectModuleBase(EffectType::kReverb, "reverb") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;
private:
    float decay_time = 1.5f, damping = 0.5f, pre_delay = 0.0f, width = 1.0f;
};

class FilterFXModule : public EffectModuleBase {
public:
    FilterFXModule() : EffectModuleBase(EffectType::kFilterFx, "filter_fx") {}
    void processEffect(const poly_float* input, poly_float* output, int num_frames) override;
    void setModel(FilterModel m) { filter.setFilterModel(m); }
    void setCutoff(float v) { filter.setCutoff(v); }
    void setResonance(float v) { filter.setResonance(v); }
private:
    DigitalSvf filter;
};

class ReorderableEffectChain : public SynthModule {
public:
    ReorderableEffectChain();
    ~ReorderableEffectChain() override = default;

    void setSampleRate(float sr) override;
    void setOversampleAmount(int amt) override;

    void setOrder(int permutation_index);

    void process(int num_frames) override;

    int numInputs() const override { return 1; }
    int numOutputs() const override { return 1; }
    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

private:
    std::array<std::unique_ptr<EffectModuleBase>, kNumEffects> effects;
    std::array<EffectType, kNumEffects> effect_order;
    Output outputs[1];
    int oversample = 1;
};

} // namespace spectral