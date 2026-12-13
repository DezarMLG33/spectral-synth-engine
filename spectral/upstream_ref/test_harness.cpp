#include <complex>
#include <vector>
#include <utility>
#include <fstream>
#include <cstdint>

#include "kissfft/kissfft.h"

#include "JuceHeader.h"
#include "tuning.h"

#include "synthesis.cpp"
#include "line_generator.cpp"
#include "synth_parameters.cpp"
#include "synth_types.cpp"

static void writeWav(const std::string& path, const std::vector<float>& left, const std::vector<float>& right, int sample_rate) {
    uint32_t num_samples = static_cast<uint32_t>(left.size());
    uint32_t data_size = num_samples * 2 * sizeof(int16_t);
    uint32_t chunk_size = 36 + data_size;

    std::ofstream out(path, std::ios::binary);
    out.write("RIFF", 4);
    out.write(reinterpret_cast<const char*>(&chunk_size), 4);
    out.write("WAVEfmt ", 8);
    uint32_t fmt_size = 16;
    uint16_t audio_fmt = 1;
    uint16_t channels = 2;
    uint32_t sr = sample_rate;
    uint32_t byte_rate = sample_rate * 2 * sizeof(int16_t);
    uint16_t block_align = 2 * sizeof(int16_t);
    uint16_t bits = 16;
    out.write(reinterpret_cast<const char*>(&fmt_size), 4);
    out.write(reinterpret_cast<const char*>(&audio_fmt), 2);
    out.write(reinterpret_cast<const char*>(&channels), 2);
    out.write(reinterpret_cast<const char*>(&sr), 4);
    out.write(reinterpret_cast<const char*>(&byte_rate), 4);
    out.write(reinterpret_cast<const char*>(&block_align), 2);
    out.write(reinterpret_cast<const char*>(&bits), 2);
    out.write("data", 4);
    out.write(reinterpret_cast<const char*>(&data_size), 4);

    for (uint32_t i = 0; i < num_samples; ++i) {
        float l = std::max(-1.0f, std::min(1.0f, left[i]));
        float r = std::max(-1.0f, std::min(1.0f, right[i]));
        int16_t il = static_cast<int16_t>(l * 32767.0f);
        int16_t ir = static_cast<int16_t>(r * 32767.0f);
        out.write(reinterpret_cast<const char*>(&il), 2);
        out.write(reinterpret_cast<const char*>(&ir), 2);
    }
}

int main() {
    vital::SoundEngine engine;
    Tuning tuning;
    engine.setTuning(&tuning);

    // Initialize controls to default values
    vital::control_map controls = engine.getControls();
    for (auto& control : controls) {
        vital::ValueDetails details = vital::Parameters::getDetails(control.first);
        control.second->set(details.default_value);
    }
    controls["osc_1_on"]->set(1.0f);

    engine.setSampleRate(44100);
    engine.setBpm(120.0f);
    engine.checkOversampling();
    engine.updateAllModulationSwitches();

    // Load predefined Saw waveframe into Oscillator 1..3 wavetables
    const vital::WaveFrame* saw = vital::PredefinedWaveFrames::getWaveFrame(vital::PredefinedWaveFrames::kSaw);
    for (int i = 0; i < vital::kNumOscillators; ++i) {
        vital::Wavetable* wt = engine.getWavetable(i);
        if (wt) {
            wt->setNumFrames(1);
            wt->loadWaveFrame(saw, 0);
            wt->postProcess(0.0f);
        }
    }

    vital::Sample* sample = engine.getSample();
    if (sample)
        sample->init();

    for (int i = 0; i < vital::kNumLfos; ++i) {
        LineGenerator* lfo = engine.getLfoSource(i);
        if (lfo)
            lfo->initTriangle();
    }

    // Pre-process silence to settle smoothers
    static constexpr int kPreProcessSamples = 44100;
    static constexpr int kBufferSize = 64;
    double sample_time = 1.0 / 44100.0;
    double current_time = -kPreProcessSamples * sample_time;

    for (int samples = 0; samples < kPreProcessSamples; samples += kBufferSize) {
        engine.correctToTime(current_time);
        current_time += kBufferSize * sample_time;
        engine.process(kBufferSize);
    }

    // Trigger A4 (MIDI 69 = 440 Hz)
    engine.noteOn(69, 0.8f, 0, 0);

    const int kRenderSamples = 44100;
    std::vector<float> left_out;
    std::vector<float> right_out;
    left_out.reserve(kRenderSamples + 22050);
    right_out.reserve(kRenderSamples + 22050);

    float max_val = 0.0f;
    double sum_sq = 0.0;

    for (int samples = 0; samples < kRenderSamples; samples += kBufferSize) {
        engine.correctToTime(current_time);
        current_time += kBufferSize * sample_time;
        engine.process(kBufferSize);

        const vital::mono_float* out = (const vital::mono_float*)engine.output(0)->buffer;
        for (int i = 0; i < kBufferSize; ++i) {
            float l = out[vital::poly_float::kSize * i];
            float r = out[vital::poly_float::kSize * i + 1];
            left_out.push_back(l);
            right_out.push_back(r);
            max_val = std::max(max_val, std::max(std::abs(l), std::abs(r)));
            sum_sq += 0.5 * (l * l + r * r);
        }
    }

    engine.noteOff(69, 0.5f, 0, 0);

    for (int samples = 0; samples < 22050; samples += kBufferSize) {
        engine.correctToTime(current_time);
        current_time += kBufferSize * sample_time;
        engine.process(kBufferSize);

        const vital::mono_float* out = (const vital::mono_float*)engine.output(0)->buffer;
        for (int i = 0; i < kBufferSize; ++i) {
            float l = out[vital::poly_float::kSize * i];
            float r = out[vital::poly_float::kSize * i + 1];
            left_out.push_back(l);
            right_out.push_back(r);
            max_val = std::max(max_val, std::max(std::abs(l), std::abs(r)));
        }
    }

    double rms = std::sqrt(sum_sq / kRenderSamples);
    std::cout << "Rendered " << left_out.size() << " samples | Peak: " << max_val << " | RMS(note-on): " << rms << std::endl;
    writeWav("test_ref.wav", left_out, right_out, 44100);
    return 0;
}
