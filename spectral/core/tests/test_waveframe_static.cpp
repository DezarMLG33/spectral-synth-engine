#include "spectral/wave_frame.h"
#include <cstdio>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Before getWaveFrame\n");
    fflush(stderr);
    auto* wf = spectral::PredefinedWaveFrames::getWaveFrame(spectral::PredefinedWaveFrames::kSin);
    fprintf(stderr, "After getWaveFrame: %p\n", wf);
    fflush(stderr);
    return 0;
}
