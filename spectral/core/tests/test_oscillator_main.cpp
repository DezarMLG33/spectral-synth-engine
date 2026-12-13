#include "spectral/synth_oscillator.h"
#include "spectral/wavetable.h"
#include "spectral/poly_values.h"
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
        int16_t l = static_cast<int16_t>(spectral::clamp(left[i] * 32767.0f, -32768.0f, 32767.0f));
        int16_t r = static_cast<int16_t>(spectral::clamp(right[i] * 32767.0f, -32768.0f, 32767.0f));
        out.write(reinterpret_cast<const char*>(&l), 2);
        out.write(reinterpret_cast<const char*>(&r), 2);
    }
}

int main() {
    setvbuf(stderr, NULL, _IONBF, 0); // Unbuffered stderr
    fprintf(stderr, "Starting test...\n");

    fprintf(stderr, "Before setupDenormalGuard\n");
    spectral::setupDenormalGuard();
    fprintf(stderr, "After setupDenormalGuard\n");
    fprintf(stderr, "Denormal guard set\n");

    fprintf(stderr, "Creating wavetable...\n");
    spectral::Wavetable wavetable;
    fprintf(stderr, "Wavetable created\n");
    wavetable.loadDefaultWavetable();
    fprintf(stderr, "Default wavetable loaded\n");
    wavetable.postProcess(440.0f);
    fprintf(stderr, "Wavetable post-processed\n");

    fprintf(stderr, "About to create oscillator...\n");
    spectral::SynthOscillator osc;
    fprintf(stderr, "Oscillator created\n");
    osc.setWavetable(&wavetable);
    fprintf(stderr, "Wavetable set\n");
    osc.setSampleRate(44100.0f);
    fprintf(stderr, "Sample rate set\n");
    osc.setOversampleAmount(1);
    fprintf(stderr, "Oversample set\n");

    osc.setOn(true);
    osc.setLevel(0.5f);
    osc.setUnisonVoices(1);
    osc.setDistortionType(spectral::OscDistortionType::kNoDistortion);
    fprintf(stderr, "Oscillator configured\n");

    for (int i = 0; i < 100; ++i) osc.process(64);
    printf("Warmup done\n");
    fflush(stdout);

    osc.resetPhase();
    printf("Phase reset\n");
    fflush(stdout);

    const int sr = 44100, block = 256, blocks = sr / block;
    std::vector<float> left, right;
    left.reserve(sr);
    right.reserve(sr);

    for (int b = 0; b < blocks; ++b) {
        osc.process(block);

        const spectral::poly_float* out = osc.output(spectral::SynthOscillator::kAudioOut).data();
        for (int i = 0; i < block; ++i) {
            left.push_back(out[i][0]);
            right.push_back(out[i][1]);
        }
        if (b % 50 == 0) {
            printf("Block %d done\n", b);
            fflush(stdout);
        }
    }
    printf("Processing done. Samples: %zu\n", left.size());
    fflush(stdout);

    printf("First sample: L=%.4f R=%.4f\n", left[0], right[0]);
    fflush(stdout);

    float sum_sq = 0.0f;
    for (size_t i = 0; i < left.size(); ++i) sum_sq += left[i]*left[i] + right[i]*right[i];
    float rms = std::sqrt(sum_sq / (left.size() * 2));
    printf("RMS: %.4f\n", rms);
    fflush(stdout);

    writeWav("osc_test.wav", left, right, sr);
    printf("WAV written\n");
    fflush(stdout);

    return 0;
}