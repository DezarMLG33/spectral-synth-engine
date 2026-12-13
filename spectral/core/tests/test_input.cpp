#include "spectral/processor.h"
#include <cstdio>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Before Input construction\n");
    fflush(stderr);
    spectral::Input in;
    fprintf(stderr, "After Input construction\n");
    fflush(stderr);
    
    return 0;
}