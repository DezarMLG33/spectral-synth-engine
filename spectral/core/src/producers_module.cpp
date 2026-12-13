#include "spectral/producers_module.h"
#include "spectral/common.h"

namespace spectral {

OscillatorModule::OscillatorModule(const std::string& prefix)
    : SynthModule(5, 3), prefix_(prefix) {
    inputs.resize(5);
    outputs.resize(3);
    outputs[0].resize(kMaxBufferSizeOS);
    outputs[1].resize(kMaxBufferSizeOS);
    outputs[2].resize(kMaxBufferSizeOS);
}

void OscillatorModule::process(int num_frames) {
    for (int f = 0; f < num_frames; ++f) {
        float pitch_mod = 0.0f;
        if (inputs[0].source) pitch_mod = inputs[0].source->data()[f][0];

        oscillator.process(1);

        outputs[0].data()[f] = oscillator.output(SynthOscillator::kAudioOut).data()[0];
        outputs[1].data()[f] = oscillator.output(SynthOscillator::kPhaseOut).data()[0];
        outputs[2].data()[f] = oscillator.output(SynthOscillator::kFreqOut).data()[0];
    }
}

SampleModule::SampleModule(const std::string& prefix)
    : SynthModule(4, 2) {
    inputs.resize(4);
    outputs.resize(2);
    outputs[0].resize(kMaxBufferSizeOS);
    outputs[1].resize(kMaxBufferSizeOS);
}

void SampleModule::process(int num_frames) {
    for (int f = 0; f < num_frames; ++f) {
        outputs[0].data()[f] = poly_zero();
        outputs[1].data()[f] = poly_zero();
    }
}

ProducersModule::ProducersModule() : SynthModule(0, 4), sample_module("sample") {
    oscillators[0] = OscillatorModule("osc_1");
    oscillators[1] = OscillatorModule("osc_2");
    oscillators[2] = OscillatorModule("osc_3");

    for (int i = 0; i < 4; ++i) {
        outputs[i].resize(kMaxBufferSizeOS);
    }
}

void ProducersModule::process(int num_frames) {
    for (int i = 0; i < 3; ++i) {
        oscillators[i].process(num_frames);
    }
    sample_module.process(num_frames);

    outputs[0] = oscillators[0].output(0);
    outputs[1] = oscillators[1].output(0);
    outputs[2] = oscillators[2].output(0);
    outputs[3] = sample_module.output(0);
}

} // namespace spectral