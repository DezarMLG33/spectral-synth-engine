#include "spectral/processor.h"
#include <cstdio>
#include <memory>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Before dynamic Output array construction\n");
    fflush(stderr);
    auto out = std::make_unique<spectral::Output[]>(3);
    fprintf(stderr, "After dynamic Output array construction\n");
    fflush(stderr);
    
    return 0;
}