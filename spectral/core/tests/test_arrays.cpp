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
    fprintf(stderr, "Before array construction\n");
    fflush(stderr);
    TestUnisonVoice voices[16];
    fprintf(stderr, "After array construction\n");
    fflush(stderr);
    
    float phase_accum[16];
    float phase_inc_base[16];
    fprintf(stderr, "After float arrays\n");
    fflush(stderr);
    
    return 0;
}