#include "spectral/processor.h"
#include <cstdio>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Before Output construction\n");
    fflush(stderr);
    spectral::Output out;
    fprintf(stderr, "After Output construction\n");
    fflush(stderr);
    
    return 0;
}