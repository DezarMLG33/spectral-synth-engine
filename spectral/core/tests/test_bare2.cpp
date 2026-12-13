#include <cstdio>
#include <immintrin.h>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "Before __m128\n");
    fflush(stderr);
    __m128 v = _mm_setzero_ps();
    fprintf(stderr, "After __m128\n");
    fflush(stderr);
    
    fprintf(stderr, "Before _mm_malloc\n");
    fflush(stderr);
    void* ptr = _mm_malloc(16, 16);
    fprintf(stderr, "After _mm_malloc: %p\n", ptr);
    fflush(stderr);
    
    fprintf(stderr, "Before _mm_free\n");
    fflush(stderr);
    _mm_free(ptr);
    fprintf(stderr, "After _mm_free\n");
    fflush(stderr);
    
    return 0;
}