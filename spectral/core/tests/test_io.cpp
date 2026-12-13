#include "spectral/processor.h"
#include <cstdio>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Before Input construction\n");
    fflush(stderr);
    spectral::Input in;
    fprintf(stderr, "After Input construction\n");
    fflush(stderr);
    
    fprintf(stderr, "Before Output construction\n");
    fflush(stderr);
    spectral::Output out;
    fprintf(stderr, "After Output construction\n");
    fflush(stderr);
    
    fprintf(stderr, "Before Output resize\n");
    fflush(stderr);
    out.resize(128);
    fprintf(stderr, "After Output resize\n");
    fflush(stderr);
    
    return 0;
}