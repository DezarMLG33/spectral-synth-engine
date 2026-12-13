#include "spectral/filters_module.h"
#include "spectral/digital_svf.h"
#include "spectral/ladder_filter.h"
#include "spectral/diode_filter.h"
#include "spectral/dirty_filter.h"
#include "spectral/sallen_key_filter.h"
#include "spectral/comb_filter.h"
#include "spectral/formant_filter.h"
#include "spectral/phaser_filter.h"
#include "spectral/common.h"
#include <memory>

namespace spectral {

FilterModule::FilterModule(int index) : index_(index), SynthModule(6, 1) {
    inputs.resize(6);
    outputs.resize(1);
    outputs[0].resize(kMaxBufferSizeOS);
    setFilterModel(FilterModel::kAnalog);
}

FilterModule::~FilterModule() = default;

void FilterModule::setFilterModel(FilterModel model) {
    // For simplicity, use DigitalSvf for all models
    // Full implementation would swap filter types
    filter.setSampleRate(44100.0f);
    filter.setOversample(1);
}

void FilterModule::setFilterStyle(int style) {
    filter.setStyle(static_cast<SvfStyle>(style));
}

void FilterModule::process(int num_frames) {
    if (!filter_on) {
        for (int f = 0; f < num_frames; ++f) outputs[0].data()[f] = poly_zero();
        return;
    }

    poly_float sum = poly_zero();
    if (osc1_input && inputs[0].source) sum = poly_add(sum, inputs[0].source->data()[0]);
    if (osc2_input && inputs[1].source) sum = poly_add(sum, inputs[1].source->data()[0]);
    if (osc3_input && inputs[2].source) sum = poly_add(sum, inputs[2].source->data()[0]);
    if (sample_input && inputs[3].source) sum = poly_add(sum, inputs[3].source->data()[0]);
    if (filter_input && inputs[4].source) sum = poly_add(sum, inputs[4].source->data()[0]);

    float keytrack_mod = 0.0f;
    if (inputs[5].source) keytrack_mod = inputs[5].source->data()[0][0];

    filter.process(&sum, outputs[0].data(), num_frames, 69.0f, keytrack_mod, 0.0f);
}

FiltersModule::FiltersModule() : SynthModule(4, 2) {
    filters[0] = FilterModule(0);
    filters[1] = FilterModule(1);

    inputs.resize(4);
    outputs[0].resize(kMaxBufferSizeOS);
    outputs[1].resize(kMaxBufferSizeOS);
}

void FiltersModule::process(int num_frames) {
    filters[0].process(num_frames);
    filters[1].process(num_frames);

    outputs[0] = filters[0].output(0);
    outputs[1] = filters[1].output(0);
}

} // namespace spectral