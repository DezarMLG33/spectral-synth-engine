#include <cstdio>
#include <new>
#include <immintrin.h>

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
    const TestOutput* source = nullptr;
    float scale = 1.0f;
    float offset = 0.0f;
};

struct TestUnisonVoice {
    float phase = 0.0f;
    float phase_inc = 0.0f;
    float detune = 0.0f;
    float pan = 0.0f;
    float level = 1.0f;
    int   stack_offset = 0;
};

class TestOsc {
    TestUnisonVoice voices[16];
    float phase_accum[16];
    float phase_inc_base[16];
    TestInput* inputs = nullptr;
    TestOutput* outputs = nullptr;
    
public:
    TestOsc() {
        fprintf(stderr, "TestOsc: allocating inputs\n");
        fflush(stderr);
        inputs = new TestInput[5];
        fprintf(stderr, "TestOsc: allocating outputs\n");
        fflush(stderr);
        outputs = new TestOutput[3];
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
    
    // No destructor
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