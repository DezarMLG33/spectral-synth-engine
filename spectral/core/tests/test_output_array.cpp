#include "spectral/processor.h"
#include <cstdio>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Before Output array construction\n");
    fflush(stderr);
    spectral::Output out[3];
    fprintf(stderr, "After Output array construction\n");
    fflush(stderr);
    
    fprintf(stderr, "Before scope end\n");
    fflush(stderr);
    
    return 0;
}