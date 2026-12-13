#include "spectral/effect_chain.h"
#include "spectral/common.h"
#include <algorithm>

namespace spectral {

EffectModuleBase::EffectModuleBase(EffectType type, const std::string& name)
    : SynthModule(1, 1), type_(type), name_(name) {
    inputs.resize(1);
    outputs.resize(1);
    outputs[0].resize(kMaxBufferSizeOS);
}

static constexpr EffectType kEffectOrders[12][9] = {
    {EffectType::kDistortion, EffectType::kCompressor, EffectType::kFilterFx, EffectType::kEq, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser, EffectType::kDelay, EffectType::kReverb},
    {EffectType::kDistortion, EffectType::kCompressor, EffectType::kFilterFx, EffectType::kEq, EffectType::kDelay, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser, EffectType::kReverb},
    {EffectType::kDistortion, EffectType::kCompressor, EffectType::kFilterFx, EffectType::kEq, EffectType::kReverb, EffectType::kDelay, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser},
    {EffectType::kCompressor, EffectType::kDistortion, EffectType::kFilterFx, EffectType::kEq, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser, EffectType::kDelay, EffectType::kReverb},
    {EffectType::kCompressor, EffectType::kDistortion, EffectType::kFilterFx, EffectType::kEq, EffectType::kDelay, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser, EffectType::kReverb},
    {EffectType::kCompressor, EffectType::kDistortion, EffectType::kFilterFx, EffectType::kEq, EffectType::kReverb, EffectType::kDelay, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser},
    {EffectType::kFilterFx, EffectType::kDistortion, EffectType::kCompressor, EffectType::kEq, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser, EffectType::kDelay, EffectType::kReverb},
    {EffectType::kFilterFx, EffectType::kCompressor, EffectType::kDistortion, EffectType::kEq, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser, EffectType::kDelay, EffectType::kReverb},
    {EffectType::kEq, EffectType::kDistortion, EffectType::kCompressor, EffectType::kFilterFx, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser, EffectType::kDelay, EffectType::kReverb},
    {EffectType::kEq, EffectType::kCompressor, EffectType::kDistortion, EffectType::kFilterFx, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser, EffectType::kDelay, EffectType::kReverb},
    {EffectType::kDelay, EffectType::kDistortion, EffectType::kCompressor, EffectType::kFilterFx, EffectType::kEq, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser, EffectType::kReverb},
    {EffectType::kReverb, EffectType::kDistortion, EffectType::kCompressor, EffectType::kFilterFx, EffectType::kEq, EffectType::kChorus, EffectType::kFlanger, EffectType::kPhaser, EffectType::kDelay}
};

void ChorusModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    for (int f = 0; f < num_frames; ++f) output[f] = input[f];
}

void CompressorModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    for (int f = 0; f < num_frames; ++f) output[f] = input[f];
}

void DelayModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    for (int f = 0; f < num_frames; ++f) output[f] = input[f];
}

void DistortionModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    for (int f = 0; f < num_frames; ++f) output[f] = input[f];
}

void EQModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    for (int f = 0; f < num_frames; ++f) output[f] = input[f];
}

void FlangerModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    for (int f = 0; f < num_frames; ++f) output[f] = input[f];
}

void PhaserModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    for (int f = 0; f < num_frames; ++f) output[f] = input[f];
}

void ReverbModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    for (int f = 0; f < num_frames; ++f) output[f] = input[f];
}

void FilterFXModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    for (int f = 0; f < num_frames; ++f) output[f] = input[f];
}

ReorderableEffectChain::ReorderableEffectChain() : SynthModule(1, 1) {
    effects[0] = std::make_unique<ChorusModule>();
    effects[1] = std::make_unique<CompressorModule>();
    effects[2] = std::make_unique<DelayModule>();
    effects[3] = std::make_unique<DistortionModule>();
    effects[4] = std::make_unique<EQModule>();
    effects[5] = std::make_unique<FlangerModule>();
    effects[6] = std::make_unique<PhaserModule>();
    effects[7] = std::make_unique<ReverbModule>();
    effects[8] = std::make_unique<FilterFXModule>();

    for (int i = 0; i < 9; ++i) effect_order[i] = kEffectOrders[0][i];
    inputs.resize(1);
    outputs[0].resize(kMaxBufferSizeOS);
}

ReorderableEffectChain::~ReorderableEffectChain() = default;

void ReorderableEffectChain::setSampleRate(float sr) {
    for (auto& e : effects) e->setSampleRate(sr);
    sample_rate = sr;
}

void ReorderableEffectChain::setOversampleAmount(int amt) {
    oversample = amt;
    for (auto& e : effects) e->setOversample(amt);
}

void ReorderableEffectChain::setOrder(int permutation_index) {
    permutation_index = clamp(permutation_index, 0, 11);
    for (int i = 0; i < 9; ++i) effect_order[i] = kEffectOrders[permutation_index][i];
}

void ReorderableEffectChain::process(int num_frames) {
    if (!inputs[0].source) {
        outputs[0].clear();
        return;
    }

    poly_float* in = inputs[0].source->data();
    poly_float* out = outputs[0].data();

    std::vector<poly_float> temp(num_frames);
    poly_float* current_in = in;
    poly_float* current_out = temp.data();

    for (int i = 0; i < 9; ++i) {
        EffectType type = effect_order[i];
        int idx = static_cast<int>(type);
        effects[idx]->process(num_frames);
        std::swap(current_in, current_out);
    }

    for (int f = 0; f < num_frames; ++f) out[f] = current_in[f];
}

} // namespace spectral