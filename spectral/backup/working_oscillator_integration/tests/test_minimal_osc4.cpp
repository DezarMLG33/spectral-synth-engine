#include "spectral/processor.h"
#include <cstdio>

struct TestOsc {
    static constexpr int kNumInputs = 5;
    
    spectral::Input inputs[kNumInputs];
    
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
