#include "spectral/wave_frame.h"
#include "spectral/synth_constants.h"
#include "spectral/common.h"
#include <cstdio>

int main() {
    fprintf(stderr, "SIMPLE WF HELLO WORLD\n");
    fflush(stderr);
    spectral::setupDenormalGuard();
    fprintf(stderr, "After setupDenormalGuard\n");
    fflush(stderr);
    
    // Create WaveFrame directly
    fprintf(stderr, "Creating WaveFrame directly...\n");
    fflush(stderr);
    spectral::WaveFrame wf;
    fprintf(stderr, "WaveFrame created\n");
    fflush(stderr);
    fprintf(stderr, "First sample: %f\n", wf.samples[0]);
    fflush(stderr);
    
    return 0;
}