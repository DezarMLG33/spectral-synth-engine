#include "spectral/synth_oscillator.h"
#include "spectral/wavetable.h"
#include "spectral/poly_values.h"
#include "spectral/common.h"
#include <cstdio>
#include <vector>

int main() {
    printf("Starting test...\n");
    
    spectral::setupDenormalGuard();
    printf("Denormal guard set\n");

    spectral::Wavetable wavetable;
    printf("Wavetable created\n");
    wavetable.loadDefaultWavetable();
    printf("Default wavetable loaded\n");
    wavetable.postProcess(440.0f);
    printf("Wavetable post-processed\n");

    spectral::SynthOscillator osc;
    printf("Oscillator created\n");
    osc.setWavetable(&wavetable);
    printf("Wavetable set\n");
    osc.setSampleRate(44100.0f);
    printf("Sample rate set\n");
    osc.setOversampleAmount(1);
    printf("Oversample set\n");

    osc.setOn(true);
    osc.setLevel(0.5f);
    osc.setUnisonVoices(1);
    osc.setDistortionType(spectral::OscDistortionType::kNoDistortion);
    printf("Oscillator configured\n");

    for (int i = 0; i < 100; ++i) osc.process(64);
    printf("Warmup done\n");

    osc.resetPhase();
    printf("Phase reset\n");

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
    }
    printf("Processing done. Samples: %zu\n", left.size());

    printf("First sample: L=%.4f R=%.4f\n", left[0], right[0]);

    float sum_sq = 0.0f;
    for (size_t i = 0; i < left.size(); ++i) sum_sq += left[i]*left[i] + right[i]*right[i];
    float rms = std::sqrt(sum_sq / (left.size() * 2));
    printf("RMS: %.4f\n", rms);

    return 0;
}