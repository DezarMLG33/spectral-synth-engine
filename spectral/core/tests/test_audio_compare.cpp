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

    for (int i = 0; i < 3; ++i) {
        engine.getWavetable(i)->loadDefaultWavetable();
        engine.getWavetable(i)->postProcess(440.0f);
    }

    engine.setParameter("osc_1_on", 1.0f);
    engine.setParameter("osc_1_level", 0.5f);
    engine.setParameter("filter_1_on", 1.0f);
    engine.setParameter("filter_1_cutoff", 80.0f);
    engine.setParameter("filter_1_resonance", 0.3f);
    engine.setParameter("filter_1_osc1_input", 1.0f);
    engine.setParameter("env_1_attack", 0.01f);
    engine.setParameter("env_1_decay", 0.5f);
    engine.setParameter("env_1_sustain", 0.7f);
    engine.setParameter("env_1_release", 0.3f);
    engine.setParameter("volume", 0.0f);

    engine.setParameter("reverb_on", 1.0f);
    engine.setParameter("reverb_dry_wet", 0.3f);
    engine.setParameter("reverb_decay_time", 1.5f);

    const int sr = 44100, block = 64;
    const int pre_samples = 44100;  // 1 sec pre-process like reference
    const int note_samples = 44100; // 1 sec note-on
    const int release_samples = 22050; // 0.5 sec release
    const int pre_blocks = pre_samples / block;
    const int note_blocks = note_samples / block;
    const int release_blocks = release_samples / block;

    std::vector<float> left, right;
    left.reserve(sr * 2);
    right.reserve(sr * 2);

    // Pre-process silence to settle smoothers
    for (int i = 0; i < pre_blocks; ++i) {
        engine.process(block);
    }

    float max_val = 0.0f;
    double sum_sq = 0.0;

    // Trigger A4 (MIDI 69 = 440 Hz)
    engine.noteOn(69, 0.8f, 0, 0);

    for (int b = 0; b < note_blocks; ++b) {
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

    for (int b = 0; b < release_blocks; ++b) {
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

    double rms = std::sqrt(sum_sq / note_samples);
    printf("Rendered %zu samples | Peak: %.6f | RMS(note-on): %.6f\n", left.size(), max_val, rms);

    writeWav("compare_test.wav", left, right, sr);
    printf("WAV written\n");

    return 0;
}