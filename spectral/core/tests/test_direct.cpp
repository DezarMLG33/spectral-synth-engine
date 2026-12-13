#include "spectral/wave_frame.h"
#include "spectral/synth_constants.h"
#include "spectral/common.h"
#include <cstdio>

// Include the implementation directly
#include "../src/wave_frame.cpp"

int main() {
    fprintf(stderr, "DIRECT HELLO WORLD\n");
    fflush(stderr);
    spectral::setupDenormalGuard();
    fprintf(stderr, "After setupDenormalGuard\n");
    fflush(stderr);
    fprintf(stderr, "About to call getWaveFrame...\n");
    fflush(stderr);
    const spectral::WaveFrame* wf = spectral::PredefinedWaveFrames::getWaveFrame(spectral::PredefinedWaveFrames::kSaw);
    fprintf(stderr, "getWaveFrame returned, wf=%p\n", (void*)wf);
    fflush(stderr);
    if (wf) {
        fprintf(stderr, "First sample: %f\n", wf->samples[0]);
        fflush(stderr);
    }
    return 0;
}