#include "spectral/processor.h"
#include <cstdio>

struct TestOsc {
    static constexpr int kNumInputs = 5;
    static constexpr int kNumOutputs = 3;
    
    spectral::Input inputs[kNumInputs];
    spectral::Output outputs[kNumOutputs];
    
    TestOsc() {
        fprintf(stderr, "TestOsc: resizing outputs\n");
        fflush(stderr);
        for (int i = 0; i < kNumOutputs; ++i) outputs[i].resize(1024);
        fprintf(stderr, "TestOsc: constructor done\n");
        fflush(stderr);
    }
    
    ~TestOsc() {
        for (int i = 0; i < kNumOutputs; ++i) outputs[i].free();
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
