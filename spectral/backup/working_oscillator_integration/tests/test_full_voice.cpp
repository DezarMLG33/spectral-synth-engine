#include "spectral/sound_engine.h"
#include "spectral/wavetable.h"
#include "spectral/common.h"
#include <cstdio>
#include <vector>
#include <fstream>
#include <cstdint>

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
        int16_t il = static_cast<int16_t>(std::max(-1.0f, std::min(1.0f, left[i])) * 32767.0f);
        int16_t ir = static_cast<int16_t>(std::max(-1.0f, std::min(1.0f, right[i])) * 32767.0f);
        out.write(reinterpret_cast<const char*>(&il), 2);
        out.write(reinterpret_cast<const char*>(&ir), 2);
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

    const int sr = 44100, block = 256, blocks = sr * 2 / block;
    std::vector<float> left, right; left.reserve(sr * 2); right.reserve(sr * 2);

    for (int i = 0; i < 100; ++i) engine.process(block);

    engine.noteOn(60, 0.8f, 0, 0);

    for (int b = 0; b < blocks; ++b) {
        engine.process(block);

        const spectral::poly_float* out = engine.output(0)->data();
        for (int i = 0; i < block; ++i) {
            left.push_back(out[i][0]);
            right.push_back(out[i][1]);
        }
    }

    engine.noteOff(60, 0.5f, 0);

    for (int b = 0; b < sr / block; ++b) {
        engine.process(block);
        const spectral::poly_float* out = engine.output(0)->data();
        for (int i = 0; i < block; ++i) {
            left.push_back(out[i][0]);
            right.push_back(out[i][1]);
        }
    }

    writeWav("full_voice_test.wav", left, right, sr);
    printf("Rendered full_voice_test.wav\n");

    return 0;
}