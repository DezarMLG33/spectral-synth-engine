#include "spectral/synth_oscillator.h"
#include "spectral/synth_constants.h"
#include <cstdio>

struct TestUnisonVoice {
    float phase = 0.0f;
    float phase_inc = 0.0f;
    float detune = 0.0f;
    float pan = 0.0f;
    float level = 1.0f;
    int   stack_offset = 0;
};

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Testing Wavetable*\n");
    fflush(stderr);
    spectral::Wavetable* wt = nullptr;
    fprintf(stderr, "OK\n");
    
    fprintf(stderr, "Testing UnisonVoice array\n");
    fflush(stderr);
    TestUnisonVoice voices[spectral::kMaxUnison];
    fprintf(stderr, "OK\n");
    
    fprintf(stderr, "Testing float arrays\n");
    fflush(stderr);
    float phase_accum[spectral::kMaxUnison];
    float phase_inc_base[spectral::kMaxUnison];
    fprintf(stderr, "OK\n");
    
    fprintf(stderr, "Testing Input* and Output*\n");
    fflush(stderr);
    spectral::Input* inputs = nullptr;
    spectral::Output* outputs = nullptr;
    fprintf(stderr, "OK\n");
    
    return 0;
}