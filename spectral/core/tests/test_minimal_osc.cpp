#include "spectral/processor.h"
#include <cstdio>

class TestOsc : public spectral::Processor {
public:
    TestOsc() {
        fprintf(stderr, "TestOsc constructor\n");
        fflush(stderr);
    }
    ~TestOsc() override = default;
    
    void process(int num_frames) override {}
    int numInputs() const override { return 5; }
    int numOutputs() const override { return 3; }
    spectral::Input& input(int idx) override { 
        static spectral::Input dummy; 
        return dummy; 
    }
    spectral::Output& output(int idx) override { 
        static spectral::Output dummy; 
        return dummy; 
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