#include <cstdio>

struct TestUnisonVoice {
    float phase = 0.0f;
    float phase_inc = 0.0f;
    float detune = 0.0f;
    float pan = 0.0f;
    float level = 1.0f;
    int   stack_offset = 0;
};

struct TestInput {
    const void* source = nullptr;
    float scale = 1.0f;
    float offset = 0.0f;
};

struct TestOutput {
    void* buffer = nullptr;
    int num_samples = 0;
    float trigger_value = 0.0f;
    int trigger_offset = -1;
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
    return 0;
}