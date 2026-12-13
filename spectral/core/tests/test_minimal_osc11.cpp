#include "spectral/processor.h"
#include <cstdio>

struct TestOsc : spectral::Processor {
    // Don't override anything - use base class defaults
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
