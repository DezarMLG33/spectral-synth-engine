#include "spectral/synth_oscillator.h"
#include <cstdio>
#include <vector>
#include <memory>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    
    fprintf(stderr, "Testing vector<float>...\n");
    std::vector<float> phase_accum;
    phase_accum.resize(16, 0.0f);
    fprintf(stderr, "vector<float> OK\n");
    
    fprintf(stderr, "Testing vector<Input>...\n");
    std::vector<spectral::Input> inputs;
    inputs.resize(5);
    fprintf(stderr, "vector<Input> OK\n");
    
    fprintf(stderr, "Testing vector<Output>...\n");
    std::vector<spectral::Output> outputs;
    outputs.resize(3);
    fprintf(stderr, "vector<Output> OK\n");
    
    fprintf(stderr, "Testing unique_ptr<poly_float[]>...\n");
    std::unique_ptr<spectral::poly_float[]> temp_buffer = std::make_unique<spectral::poly_float[]>(1024);
    fprintf(stderr, "unique_ptr<poly_float[]> OK\n");
    
    fprintf(stderr, "All members OK\n");
    return 0;
}