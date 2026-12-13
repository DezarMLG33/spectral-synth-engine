#include <cstdio>
#include <immintrin.h>

int main() {
    setvbuf(stderr, NULL, _IONBF, 0);
    
    fprintf(stderr, "Declaring __m128 variable...\n");
    __m128 v = _mm_setzero_ps();
    fprintf(stderr, "Declared __m128 OK\n");
    
    fprintf(stderr, "Declaring __m128 array...\n");
    __m128 arr[1024];
    fprintf(stderr, "Declared __m128 array OK\n");
    
    fprintf(stderr, "Allocating __m128 array with new...\n");
    __m128* ptr = new __m128[1024];
    fprintf(stderr, "Allocated __m128 array OK\n");
    
    fprintf(stderr, "Deleting __m128 array...\n");
    delete[] ptr;
    fprintf(stderr, "Deleted __m128 array OK\n");
    
    return 0;
}