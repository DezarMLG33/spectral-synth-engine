#include "spectral/synth_oscillator.h"
#include <cstdio>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Before SynthOscillator construction\n");
    fflush(stderr);
    spectral::SynthOscillator osc;
    fprintf(stderr, "After SynthOscillator construction\n");
    fflush(stderr);
    return 0;
}