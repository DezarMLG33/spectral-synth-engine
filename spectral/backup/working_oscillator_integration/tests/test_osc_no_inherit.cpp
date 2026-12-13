#include "spectral/synth_oscillator.h"
#include <cstdio>

// Create a copy of SynthOscillator without Processor inheritance
class TestOsc {
private:
    struct UnisonVoice {
        float phase = 0.0f;
        float phase_inc = 0.0f;
        float detune = 0.0f;
        float pan = 0.0f;
        float level = 1.0f;
        int   stack_offset = 0;
    };

    struct Wavetable* wavetable = nullptr;

    float sample_rate = 44100.0f;
    int   oversample  = 1;

    float transpose = 0.0f;
    float tune = 0.0f;

    int unison_voices = 1;
    float unison_detune = 0.5f;
    float unison_blend = 0.8f;
    float detune_power = 1.5f;
    float detune_range = 2.0f;
    int stack_style = 0;

    float phase_offset = 0.0f;
    float distortion_phase = 0.5f;
    float random_phase = 1.0f;

    float level = 0.70710678119f;
    float pan = 0.0f;
    float stereo_spread = 1.0f;

    float wave_frame = 0.0f;
    float frame_spread = 0.0f;
    bool smooth_interp = false;
    bool spectral_unison = true;

    int distortion_type = 0;
    float distortion_amount = 0.5f;
    float distortion_spread = 0.0f;

    int spectral_morph_type = 0;
    float spectral_morph_amount = 0.5f;
    float spectral_morph_spread = 0.0f;

    bool active = false;

    UnisonVoice voices[16];
    float phase_accum[16];
    float phase_inc_base[16];

    bool frame_fade_active = false;
    int  fade_from = 0, fade_to = 0;
    int  fade_frames_left = 0;
    float fade_pos = 0.0f, fade_inc = 0.0f;

    spectral::Input* inputs = nullptr;
    spectral::Output* outputs = nullptr;

public:
    TestOsc() {
        fprintf(stderr, "TestOsc: allocating inputs\n");
        fflush(stderr);
        inputs = new spectral::Input[5];
        fprintf(stderr, "TestOsc: allocating outputs\n");
        fflush(stderr);
        outputs = new spectral::Output[3];
        fprintf(stderr, "TestOsc: resizing outputs\n");
        fflush(stderr);
        for (int i = 0; i < 3; ++i) outputs[i].resize(1024);
        fprintf(stderr, "TestOsc: initializing phase arrays\n");
        fflush(stderr);
        for (int i = 0; i < 16; ++i) {
            phase_accum[i] = 0.0f;
            phase_inc_base[i] = 0.0f;
        }
        fprintf(stderr, "TestOsc: constructor done\n");
        fflush(stderr);
    }
    
    ~TestOsc() {
        for (int i = 0; i < 3; ++i) outputs[i].free();
        delete[] inputs;
        delete[] outputs;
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