#pragma once

#include "spectral/processor.h"
#include "spectral/synth_oscillator.h"
#include "spectral/sample_source.h"
#include "spectral/synth_constants.h"
#include <array>
#include <memory>

namespace spectral {

class OscillatorModule : public SynthModule {
public:
    OscillatorModule(const std::string& prefix);
    ~OscillatorModule() override = default;

    void setWavetable(Wavetable* wt) { oscillator.setWavetable(wt); }
    SynthOscillator& getOscillator() { return oscillator; }

    void setOn(bool v) { oscillator.setOn(v); }
    void setTranspose(float v) { oscillator.setTranspose(v); }
    void setTune(float v) { oscillator.setTune(v); }
    void setPan(float v) { oscillator.setPan(v); }
    void setLevel(float v) { oscillator.setLevel(v); }
    void setUnisonVoices(int v) { oscillator.setUnisonVoices(v); }
    void setUnisonDetune(float v) { oscillator.setUnisonDetune(v); }
    void setUnisonBlend(float v) { oscillator.setUnisonBlend(v); }
    void setDetunePower(float v) { oscillator.setDetunePower(v); }
    void setDetuneRange(float v) { oscillator.setDetuneRange(v); }
    void setStackStyle(UnisonStackType v) { oscillator.setStackStyle(v); }
    void setPhase(float v) { oscillator.setPhase(v); }
    void setDistortionPhase(float v) { oscillator.setDistortionPhase(v); }
    void setRandomPhase(float v) { oscillator.setRandomPhase(v); }
    void setSmoothInterpolation(bool v) { oscillator.setSmoothInterpolation(v); }
    void setSpectralUnison(bool v) { oscillator.setSpectralUnison(v); }
    void setWaveFrame(float v) { oscillator.setWaveFrame(v); }
    void setFrameSpread(float v) { oscillator.setFrameSpread(v); }
    void setStereoSpread(float v) { oscillator.setStereoSpread(v); }
    void setDistortionType(OscDistortionType v) { oscillator.setDistortionType(v); }
    void setDistortionAmount(float v) { oscillator.setDistortionAmount(v); }
    void setDistortionSpread(float v) { oscillator.setDistortionSpread(v); }
    void setSpectralMorphType(SpectralMorphType v) { oscillator.setSpectralMorphType(v); }
    void setSpectralMorphAmount(float v) { oscillator.setSpectralMorphAmount(v); }
    void setSpectralMorphSpread(float v) { oscillator.setSpectralMorphSpread(v); }
    void setDestination(int v) { destination = v; }
    void setMidiTrack(bool v) { midi_track = v; }

    void process(int num_frames) override;

    int numInputs() const override { return 5; }
    int numOutputs() const override { return 3; }

    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

private:
    std::string prefix_;
    SynthOscillator oscillator;
    int destination = 0;
    bool midi_track = true;

    SmoothValue transpose_smooth;
    SmoothValue tune_smooth;
    SmoothValue level_smooth;
    SmoothValue pan_smooth;
    SmoothValue wave_frame_smooth;
};

class SampleModule : public SynthModule {
public:
    SampleModule(const std::string& prefix);
    ~SampleModule() override = default;

    SampleSource& getSample() { return sample; }

    void setOn(bool v) { sample_on = v; }
    void setLevel(float v) { sample.setLevel(v); }
    void setPan(float v) { sample.setPan(v); }
    void setTranspose(float v) { sample.setTranspose(v); }
    void setTune(float v) { sample.setTune(v); }
    void setLoop(bool v) { sample.setLoop(v); }
    void setRandomPhase(bool v) { sample.setRandomPhase(v); }
    void setKeytrack(bool v) { sample.setKeytrack(v); }
    void setDestination(int v) { destination = v; }

    void process(int num_frames) override;

    int numInputs() const override { return 4; }
    int numOutputs() const override { return 2; }

    Input& input(int idx) override { return inputs[idx]; }
    Output& output(int idx) override { return outputs[idx]; }

private:
    SampleSource sample;
    bool sample_on = false;
    int destination = 0;
};

class ProducersModule : public SynthModule {
public:
    ProducersModule();
    ~ProducersModule() override = default;

    void setWavetables(Wavetable* wt[3]) {
        for (int i = 0; i < 3; ++i) oscillators[i].setWavetable(wt[i]);
    }

    OscillatorModule& getOscillator(int idx) { return oscillators[idx]; }
    SampleModule& getSample() { return sample_module; }

    void setFilterInputs(Output* f1_out, Output* f2_out) {
        filter1_out = f1_out;
        filter2_out = f2_out;
    }

    void process(int num_frames) override;

    int numInputs() const override { return 0; }
    int numOutputs() const override { return 4; }

    Input& input(int idx) override { static Input dummy; return dummy; }
    Output& output(int idx) override { return outputs[idx]; }

private:
    std::array<OscillatorModule, 3> oscillators;
    SampleModule sample_module{"sample"};
    Output* filter1_out = nullptr;
    Output* filter2_out = nullptr;
    Output outputs[4];
};

} // namespace spectral