#include "spectral/common.h"
#include "spectral/wave_frame.h"
#include <cstdio>

int main() {
    fprintf(stderr, "HELLO WORLD\n");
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