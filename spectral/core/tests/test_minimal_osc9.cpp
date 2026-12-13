#include "spectral/synth_oscillator.h"
#include "spectral/wavetable.h"
#include <cstdio>

struct TestOsc {
    static constexpr int kNumInputs = 5;
    static constexpr int kNumOutputs = 3;
    static constexpr int kMaxUnison = 16;
    
    struct UnisonVoice {
        float phase = 0.0f;
        float phase_inc = 0.0f;
        float detune = 0.0f;
        float pan = 0.0f;
        float level = 1.0f;
        int   stack_offset = 0;
    };
    
    spectral::Wavetable* wavetable = nullptr;
    UnisonVoice voices[kMaxUnison];
    float phase_accum[kMaxUnison];
    float phase_inc_base[kMaxUnison];
    spectral::Input inputs[kNumInputs];
    spectral::Output outputs[kNumOutputs];
    
    TestOsc() {
        fprintf(stderr, "TestOsc: constructor done\n");
        fflush(stderr);
    }
};

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Before TestOsc construction\n");
    fflush(stderr);
    TestOsc osc;
    fprintf(stderr, "After TestOsc construction\n");
    fflush(stderr);
    return 0;
}
