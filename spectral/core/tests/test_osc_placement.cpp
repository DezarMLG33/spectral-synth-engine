#include "spectral/synth_oscillator.h"
#include <cstdio>
#include <new>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Allocating memory\n");
    fflush(stderr);
    void* mem = ::operator new(sizeof(spectral::SynthOscillator), std::align_val_t(16));
    fprintf(stderr, "Memory allocated at %p\n", mem);
    fflush(stderr);
    
    fprintf(stderr, "Calling placement new\n");
    fflush(stderr);
    spectral::SynthOscillator* osc = new (mem) spectral::SynthOscillator();
    fprintf(stderr, "Placement new done\n");
    fflush(stderr);
    
    osc->~SynthOscillator();
    ::operator delete(mem, std::align_val_t(16));
    fprintf(stderr, "Done\n");
    fflush(stderr);
    return 0;
}