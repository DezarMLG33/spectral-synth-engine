#include "spectral/synth_oscillator.h"
#include <cstdio>
#include <memory>
#include <immintrin.h>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    
    fprintf(stderr, "Declaring unique_ptr<__m128[]>...\n");
    std::unique_ptr<__m128[]> temp_buffer;
    fprintf(stderr, "Declared unique_ptr<__m128[]> OK\n");
    
    fprintf(stderr, "Initializing unique_ptr<__m128[]>...\n");
    temp_buffer = std::make_unique<__m128[]>(1024);
    fprintf(stderr, "Initialized unique_ptr<__m128[]> OK\n");
    
    return 0;
}