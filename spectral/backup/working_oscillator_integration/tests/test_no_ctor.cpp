#include <cstdio>
#include <immintrin.h>

struct TestUnisonVoice {
    float phase = 0.0f;
    float phase_inc = 0.0f;
    float detune = 0.0f;
    float pan = 0.0f;
    float level = 1.0f;
    int   stack_offset = 0;
};

struct TestOutput {
    void* buffer = nullptr;
    int num_samples = 0;
    float trigger_value = 0.0f;
    int trigger_offset = -1;
    
    void resize(int num_frames) {
        buffer = _mm_malloc(num_frames * 16, 16);
        num_samples = num_frames;
    }
    void free() {
        if (buffer) _mm_free(buffer);
    }
};

struct TestInput {
    const void* source = nullptr;
    float scale = 1.0f;
    float offset = 0.0f;
};

struct TestOsc {
    TestUnisonVoice voices[16];
    float phase_accum[16];
    float phase_inc_base[16];
    TestInput* inputs = nullptr;
    TestOutput* outputs = nullptr;
};

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Before TestOsc construction\n");
    fflush(stderr);
    TestOsc osc;
    fprintf(stderr, "After TestOsc construction\n");
    fflush(stderr);
    
    fprintf(stderr, "Allocating inputs\n");
    fflush(stderr);
    osc.inputs = new TestInput[5];
    fprintf(stderr, "Allocating outputs\n");
    fflush(stderr);
    osc.outputs = new TestOutput[3];
    fprintf(stderr, "Resizing outputs\n");
    fflush(stderr);
    for (int i = 0; i < 3; ++i) osc.outputs[i].resize(1024);
    fprintf(stderr, "Done\n");
    fflush(stderr);
    
    return 0;
}