#pragma once

#include <cstdint>
#include <immintrin.h>
#include <memory>

namespace spectral {

using poly_float = __m128;
using poly_int   = __m128i;

static constexpr int kPolySize = 4;

static constexpr int kMaxBufferSize = 128;
static constexpr int kMaxOversample   = 8;
static constexpr int kMaxBufferSizeOS = kMaxBufferSize * kMaxOversample;

constexpr bool isAligned(const void* ptr, size_t alignment = 16) {
    return (reinterpret_cast<uintptr_t>(ptr) & (alignment - 1)) == 0;
}

inline poly_float poly_zero() { return _mm_setzero_ps(); }
inline poly_float poly_splat(float v) { return _mm_set1_ps(v); }
inline poly_float poly_load(const float* p) { return _mm_load_ps(p); }
inline poly_float poly_loadu(const float* p) { return _mm_loadu_ps(p); }
inline void poly_store(float* p, poly_float v) { _mm_store_ps(p, v); }
inline void poly_storeu(float* p, poly_float v) { _mm_storeu_ps(p, v); }

inline poly_float poly_add(poly_float a, poly_float b) { return _mm_add_ps(a, b); }
inline poly_float poly_sub(poly_float a, poly_float b) { return _mm_sub_ps(a, b); }
inline poly_float poly_mul(poly_float a, poly_float b) { return _mm_mul_ps(a, b); }
inline poly_float poly_div(poly_float a, poly_float b) { return _mm_div_ps(a, b); }
inline poly_float poly_sqrt(poly_float a) { return _mm_sqrt_ps(a); }
inline poly_float poly_min(poly_float a, poly_float b) { return _mm_min_ps(a, b); }
inline poly_float poly_max(poly_float a, poly_float b) { return _mm_max_ps(a, b); }

inline poly_float poly_blend(poly_float a, poly_float b, int mask) {
    return _mm_blend_ps(a, b, mask);
}

inline float poly_hadd(poly_float a) {
    __m128 shuf = _mm_movehdup_ps(a);
    __m128 sums = _mm_add_ps(a, shuf);
    shuf = _mm_movehl_ps(shuf, sums);
    sums = _mm_add_ss(sums, shuf);
    return _mm_cvtss_f32(sums);
}

inline poly_int poly_int_zero() { return _mm_setzero_si128(); }
inline poly_int poly_int_splat(int32_t v) { return _mm_set1_epi32(v); }
inline poly_int poly_int_load(const int32_t* p) { return _mm_load_si128(reinterpret_cast<const __m128i*>(p)); }
inline void poly_int_store(int32_t* p, poly_int v) { _mm_store_si128(reinterpret_cast<__m128i*>(p), v); }

inline poly_float poly_int_to_float(poly_int a) { return _mm_cvtepi32_ps(a); }

inline poly_float poly_pi() { return poly_splat(3.14159265358979323846f); }
inline poly_float poly_2pi() { return poly_splat(6.28318530717958647692f); }
inline poly_float poly_inv_2pi() { return poly_splat(0.15915494309189533576f); }
inline poly_float poly_deg_to_rad() { return poly_splat(0.01745329251994329576f); }

// Aligned unique_ptr for SSE/AVX types
template <typename T>
struct AlignedDeleter {
    void operator()(T* ptr) const {
        if (ptr) _mm_free(ptr);
    }
};

// Specialization for array types
template <typename T>
struct AlignedDeleter<T[]> {
    void operator()(T* ptr) const {
        if (ptr) _mm_free(ptr);
    }
};

template <typename T>
using aligned_unique_ptr = std::unique_ptr<T, AlignedDeleter<T>>;

template <typename T>
inline aligned_unique_ptr<T[]> make_aligned_unique(size_t count) {
    return aligned_unique_ptr<T[]>(static_cast<T*>(_mm_malloc(count * sizeof(T), 16)));
}

} // namespace spectral