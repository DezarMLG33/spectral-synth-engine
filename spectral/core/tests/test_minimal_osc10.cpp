#include "spectral/processor.h"
#include <cstdio>

struct TestOsc : spectral::Processor {
    TestOsc() {
        fprintf(stderr, "TestOsc: constructor done\n");
        fflush(stderr);
    }
    
    void process(int) override {}
    void setSampleRate(float) override {}
    void setOversampleAmount(int) override {}
    int numInputs() const override { return 0; }
    int numOutputs() const override { return 0; }
    spectral::Input& input(int) override { static spectral::Input dummy; return dummy; }
    spectral::Output& output(int) override { static spectral::Output dummy; return dummy; }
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
