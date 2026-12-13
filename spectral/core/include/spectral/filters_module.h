#pragma once

#include "spectral/synth_module.h"
#include "spectral/synth_constants.h"
#include <array>
#include <memory>

namespace spectral {

class FilterModule : public SynthModule {
public:
    FilterModule(int index);
    ~FilterModule() override = default;

    void setFilterModel(FilterModel model);
    void setFilterStyle(int style);

    void setCutoff(float v) { filter.setCutoff(v); }
    void setResonance(float v) { filter.setResonance(v); }
    void setDrive(float v) { filter.setDrive(v); }
    void setBlend(float v) { filter.setBlend(v); }
    void setKeytrack(float v) { filter.setKeytrack(v); }
    void setOn(bool v) { filter_on = v; }
    void setBlendTranspose(float v) { filter.setBlendTranspose(v); }
    void setFormantX(float v) { filter.setFormantX(v); }
    void setFormantY(float v) { filter.setFormantY(v); }
    void setFormantTranspose(float v) { filter.setFormantTranspose(v); }
    void setFormantResonance(float v) { filter.setFormantResonance(v); }
    void setFormantSpread(float v) { filter.setFormantSpread(v); }

    void setOsc1Input(bool v) { osc1_input = v; }
    void setOsc2Input(bool v) { osc2_input = v; }
    void setOsc3Input(bool v) { osc3_input = v; }
    void setSampleInput(bool v) { sample_input = v; }
    void setFilterInput(bool v) { filter_input = v; }

    void process(int num_frames) override;

    int numInputs() const override { return 6; }
    int numOutputs() const override { return 1; }

    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

    SynthFilter* getFilter() { return &filter; }

private:
    int index_;
    DigitalSvf filter;
    bool filter_on = false;

    bool osc1_input = false, osc2_input = false, osc3_input = false;
    bool sample_input = false, filter_input = false;

    SmoothValue cutoff_smooth;
    SmoothValue resonance_smooth;
};

class FiltersModule : public SynthModule {
public:
    FiltersModule();
    ~FiltersModule() override = default;

    FilterModule& getFilter(int idx) { return filters[idx]; }

    void process(int num_frames) override;

    int numInputs() const override { return 4; }
    int numOutputs() const override { return 2; }

    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

private:
    std::array<FilterModule, 2> filters;
    Output outputs[2];
};

} // namespace spectral