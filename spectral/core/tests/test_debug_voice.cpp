#include "spectral/sound_engine.h"
#include "spectral/common.h"
#include <cstdio>
#include <vector>
#include <fstream>
#include <cstdint>
#include <cmath>

void writeWav(const char* path, const std::vector<float>& left, const std::vector<float>& right, int sr) {
    uint32_t n = static_cast<uint32_t>(left.size());
    uint32_t data_size = n * 2 * sizeof(int16_t);
    uint32_t chunk_size = 36 + data_size;

    std::ofstream out(path, std::ios::binary);
    out.write("RIFF", 4);
    out.write(reinterpret_cast<const char*>(&chunk_size), 4);
    out.write("WAVEfmt ", 8);
    uint32_t fmt_size = 16; uint16_t audio_fmt = 1, channels = 2;
    uint32_t sample_rate = sr, byte_rate = sr * 4; uint16_t block_align = 4, bits = 16;
    out.write(reinterpret_cast<const char*>(&fmt_size), 4);
    out.write(reinterpret_cast<const char*>(&audio_fmt), 2);
    out.write(reinterpret_cast<const char*>(&channels), 2);
    out.write(reinterpret_cast<const char*>(&sample_rate), 4);
    out.write(reinterpret_cast<const char*>(&byte_rate), 4);
    out.write(reinterpret_cast<const char*>(&block_align), 2);
    out.write(reinterpret_cast<const char*>(&bits), 2);
    out.write("data", 4);
    out.write(reinterpret_cast<const char*>(&data_size), 4);

    for (uint32_t i = 0; i < n; ++i) {
        int16_t l = static_cast<int16_t>(std::max(-1.0f, std::min(1.0f, left[i])) * 32767.0f);
        int16_t r = static_cast<int16_t>(std::max(-1.0f, std::min(1.0f, right[i])) * 32767.0f);
        out.write(reinterpret_cast<const char*>(&l), 2);
        out.write(reinterpret_cast<const char*>(&r), 2);
    }
}

int main() {
    spectral::setupDenormalGuard();

    spectral::SoundEngine engine;
    engine.init(44100.0f, 8);
    engine.setOversampleAmount(1);
    engine.setBpm(120.0f);

    // Load Saw waveframe into oscillator 1 wavetable (matching reference)
    const spectral::WaveFrame* saw = spectral::PredefinedWaveFrames::getWaveFrame(spectral::PredefinedWaveFrames::kSaw);
    for (int i = 0; i < 3; ++i) {
        spectral::Wavetable* wt = engine.getWavetable(i);
        if (wt) {
            wt->setNumFrames(1);
            wt->loadWaveFrame(saw, 0);
            wt->postProcess(0.0f);
        }
    }

    // Initialize controls to defaults (matching reference)
    auto& controls = engine.getControls();
    for (auto& ctrl : controls) {
        // Parameters are already set to defaults in init()
    }
    engine.setParameter("osc_1_on", 1.0f);

    const int sr = 44100, block = 64;
    const int pre_samples = 44100;  // 1 second pre-process
    const int render_samples = 44100;  // 1 second note-on
    const int release_samples = 22050;  // 0.5 second release
    std::vector<float> left, right;
    left.reserve(pre_samples + render_samples + release_samples);
    right.reserve(pre_samples + render_samples + release_samples);

    double current_time = -pre_samples * (1.0 / sr);

    // Pre-process silence to settle smoothers
    for (int samples = 0; samples < pre_samples; samples += block) {
        engine.correctToTime(current_time);
        current_time += block * (1.0 / sr);
        engine.process(block);
    }

    printf("Before noteOn, active voices: %d\n", engine.getActiveVoiceCount());

    // Trigger A4 (MIDI 69 = 440 Hz) with velocity 0.8
    engine.noteOn(69, 0.8f, 0, 0);

    printf("After noteOn, active voices: %d\n", engine.getActiveVoiceCount());

    float max_val = 0.0f;
    double sum_sq = 0.0;

    // Render note-on portion
    for (int samples = 0; samples < render_samples; samples += block) {
        engine.correctToTime(current_time);
        current_time += block * (1.0 / sr);
        engine.process(block);

        const spectral::poly_float* out = engine.output(0)->data();
        for (int i = 0; i < block; ++i) {
            float l = out[i][0];
            float r = out[i][1];
            left.push_back(l);
            right.push_back(r);
            max_val = std::max(max_val, std::max(std::abs(l), std::abs(r)));
            sum_sq += 0.5 * (l * l + r * r);
        }
    }

    engine.noteOff(69, 0.5f, 0);

    // Render release portion
    for (int samples = 0; samples < release_samples; samples += block) {
        engine.correctToTime(current_time);
        current_time += block * (1.0 / sr);
        engine.process(block);

        const spectral::poly_float* out = engine.output(0)->data();
        for (int i = 0; i < block; ++i) {
            float l = out[i][0];
            float r = out[i][1];
            left.push_back(l);
            right.push_back(r);
            max_val = std::max(max_val, std::max(std::abs(l), std::abs(r)));
        }
    }

    double rms = std::sqrt(sum_sq / render_samples);
    printf("Rendered %zu samples | Peak: %.6f | RMS(note-on): %.6f\n", left.size(), max_val, rms);
    printf("After noteOff, active voices: %d\n", engine.getActiveVoiceCount());

    writeWav("debug_voice.wav", left, right, sr);
    printf("WAV written\n");

    return 0;
}