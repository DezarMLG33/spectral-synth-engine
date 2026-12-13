#include "spectral/synth_oscillator.h"
#include <cstdio>
#include <memory>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    
    fprintf(stderr, "Declaring unique_ptr...\n");
    std::unique_ptr<spectral::poly_float[]> temp_buffer;
    fprintf(stderr, "Declared unique_ptr OK\n");
    
    fprintf(stderr, "Initializing unique_ptr...\n");
    temp_buffer = std::make_unique<spectral::poly_float[]>(1024);
    fprintf(stderr, "Initialized unique_ptr OK\n");
    
    return 0;
}