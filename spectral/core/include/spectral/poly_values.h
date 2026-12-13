#pragma once

#include "spectral/common.h"
#include <cstdint>
#include <immintrin.h>
#include <memory>

namespace spectral {

using poly_float = __m128;
using poly_int   = __m128i;

static constexpr int kPolySize = 4;

static constexpr int kMaxBufferSize = 256;
static constexpr int kMaxOversample   = 8;
static constexpr int kMaxBufferSizeOS = kMaxBufferSize * kMaxOversample;

// Vital-compatible constants
static constexpr uint32_t kFullMask = 0xFFFFFFFFu;
static constexpr uint32_t kNotSignMask = 0x7FFFFFFFu;

// Mask constants (matching Vital's constants namespace)
// Lane layout: [voice0_left, voice0_right, voice1_left, voice1_right] = [0, 1, 2, 3]
// Use static const instead of constexpr because _mm_set_ps is not constexpr
static const poly_float kFirstMask = _mm_set_ps(0.0f, 0.0f, -0.0f, -0.0f);  // lanes 0,1 = 1.0, lanes 2,3 = 0.0
static const poly_float kSecondMask = _mm_set_ps(-0.0f, -0.0f, 0.0f, 0.0f); // lanes 0,1 = 0.0, lanes 2,3 = 1.0
static const poly_float kLeftMask = _mm_set_ps(0.0f, -0.0f, 0.0f, -0.0f);   // lanes 0,2 = 1.0, lanes 1,3 = 0.0
static const poly_float kRightMask = _mm_set_ps(-0.0f, 0.0f, -0.0f, 0.0f);  // lanes 0,2 = 0.0, lanes 1,3 = 1.0

// Sample rate constants
static constexpr int kMaxSampleRate = 192000;

// Helper to construct poly_float from 4 values (lane 3, 2, 1, 0 - reverse order for _mm_set_ps)
inline poly_float poly_make(float v3, float v2, float v1, float v0) {
    return _mm_set_ps(v3, v2, v1, v0);
}

// Helper to construct poly_int from 4 values (lane 3, 2, 1, 0 - reverse order for _mm_set_epi32)
inline poly_int poly_int_make(int v3, int v2, int v1, int v0) {
    return _mm_set_epi32(v3, v2, v1, v0);
}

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

// Bitwise operations (Vital uses these for mask arithmetic).
inline poly_float poly_and(poly_float a, poly_float b) { return _mm_and_ps(a, b); }
inline poly_float poly_andnot(poly_float a, poly_float b) { return _mm_andnot_ps(a, b); }
inline poly_float poly_or(poly_float a, poly_float b) { return _mm_or_ps(a, b); }
inline poly_float poly_xor(poly_float a, poly_float b) { return _mm_xor_ps(a, b); }

// Comparisons return an all-ones/all-zeros lane mask (poly_mask semantics).
inline poly_float poly_lt(poly_float a, poly_float b) { return _mm_cmplt_ps(a, b); }
inline poly_float poly_gt(poly_float a, poly_float b) { return _mm_cmpgt_ps(a, b); }
inline poly_float poly_le(poly_float a, poly_float b) { return _mm_cmple_ps(a, b); }
inline poly_float poly_ge(poly_float a, poly_float b) { return _mm_cmpge_ps(a, b); }
inline poly_float poly_eq(poly_float a, poly_float b) { return _mm_cmpeq_ps(a, b); }
inline poly_float poly_neq(poly_float a, poly_float b) { return _mm_cmpneq_ps(a, b); }

inline poly_float poly_abs(poly_float a) {
    return _mm_andnot_ps(_mm_set1_ps(-0.0f), a);
}

inline poly_float poly_neg(poly_float a) {
    return _mm_xor_ps(a, _mm_set1_ps(-0.0f));
}

inline poly_float poly_mul_add(poly_float a, poly_float b, poly_float c) {
    return _mm_add_ps(a, _mm_mul_ps(b, c));
}
inline poly_float poly_mul_sub(poly_float a, poly_float b, poly_float c) {
    return _mm_sub_ps(a, _mm_mul_ps(b, c));
}

// from + (to - from) * t
inline poly_float poly_interpolate(poly_float from, poly_float to, poly_float t) {
    return poly_mul_add(from, poly_sub(to, from), t);
}
inline poly_float poly_interpolate(poly_float from, poly_float to, float t) {
    return poly_interpolate(from, to, poly_splat(t));
}

inline poly_float poly_clamp(poly_float v, float lo, float hi) {
    return poly_max(poly_min(v, poly_splat(hi)), poly_splat(lo));
}
inline poly_float poly_clamp(poly_float v, poly_float lo, poly_float hi) {
    return poly_max(poly_min(v, hi), lo);
}

// Mask selection: (zero & ~mask) | (one & mask), expressed additively as Vital does.
inline poly_float poly_mask_load(poly_float zero_value, poly_float one_value, poly_float mask) {
    return poly_add(poly_andnot(mask, zero_value), poly_and(mask, one_value));
}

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

inline poly_int poly_int_min(poly_int a, poly_int b) { return _mm_min_epi32(a, b); }
inline poly_int poly_int_max(poly_int a, poly_int b) { return _mm_max_epi32(a, b); }
inline poly_int poly_int_add(poly_int a, poly_int b) { return _mm_add_epi32(a, b); }
inline poly_int poly_int_and(poly_int a, poly_int b) { return _mm_and_si128(a, b); }

inline poly_float poly_bitwise_and(poly_float a, poly_float b) { return _mm_and_ps(a, b); }

inline poly_int poly_int_clamp(poly_int v, int lo, int hi) {
    return poly_int_max(poly_int_min(v, poly_int_splat(hi)), poly_int_splat(lo));
}

// SSE2 conversion (round to nearest even, matching _mm_cvtps_epi32).
inline poly_int poly_to_int(poly_float a) { return _mm_cvtps_epi32(a); }
inline poly_float poly_to_float(poly_int a) { return _mm_cvtepi32_ps(a); }
inline poly_int poly_reinterpret_int(poly_float a) { return _mm_castps_si128(a); }
inline poly_float poly_reinterpret_float(poly_int a) { return _mm_castsi128_ps(a); }

template <int shift>
inline poly_int poly_shift_left(poly_int a) { return _mm_slli_epi32(a, shift); }
template <int shift>
inline poly_int poly_shift_right(poly_int a) { return _mm_srli_epi32(a, shift); }

inline poly_float poly_trunc(poly_float a) { return poly_to_float(poly_to_int(a)); }

inline poly_float poly_floor(poly_float a) {
    poly_float truncated = poly_trunc(a);
    return poly_add(truncated, poly_and(poly_splat(-1.0f), poly_gt(truncated, a)));
}

inline poly_int poly_floor_to_int(poly_float a) { return poly_to_int(poly_floor(a)); }
inline poly_int poly_round_to_int(poly_float a) { return poly_floor_to_int(poly_add(a, poly_splat(0.5f))); }

// 2^integer built by constructing floats from exponents.
inline poly_float poly_pow2_to_float(poly_int value) {
    return poly_reinterpret_float(poly_shift_left<23>(poly_int_add(value, poly_int_splat(127))));
}

inline poly_float poly_pi() { return poly_splat(3.14159265358979323846f); }
inline poly_float poly_2pi() { return poly_splat(6.28318530717958647692f); }
inline poly_float poly_inv_2pi() { return poly_splat(0.15915494309189533576f); }
inline poly_float poly_deg_to_rad() { return poly_splat(0.01745329251994329576f); }

// ─── Stereo/voice swap utilities (Vital-compatible) ───
inline poly_float swapStereo(poly_float value) {
    // Swap lanes (0,1,2,3) -> (2,3,0,1)
    return _mm_shuffle_ps(value, value, _MM_SHUFFLE(2, 3, 0, 1));
}

inline poly_int swapStereo(poly_int value) {
    return _mm_shuffle_epi32(value, _MM_SHUFFLE(2, 3, 0, 1));
}

inline poly_float swapVoices(poly_float value) {
    // Swap lanes (0,1,2,3) -> (1,0,3,2)
    return _mm_shuffle_ps(value, value, _MM_SHUFFLE(1, 0, 3, 2));
}

inline poly_int swapVoices(poly_int value) {
    return _mm_shuffle_epi32(value, _MM_SHUFFLE(1, 0, 3, 2));
}

// ─── Lane extraction and vector operations (Vital-compatible) ───
// Extract individual lanes from poly_float (returns float)
inline float poly_get_lane(poly_float v, int lane) {
    alignas(16) float tmp[4];
    _mm_store_ps(tmp, v);
    return tmp[lane];
}

// Set individual lane in poly_float
inline poly_float poly_set_lane(poly_float v, int lane, float value) {
    alignas(16) float tmp[4];
    _mm_store_ps(tmp, v);
    tmp[lane] = value;
    return _mm_load_ps(tmp);
}

// Sum all lanes of poly_float, returning a poly_float with all lanes = sum
inline poly_float poly_hadd_ps(poly_float a) {
    // Horizontal add: sum all 4 lanes
    __m128 shuf = _mm_movehdup_ps(a);
    __m128 sums = _mm_add_ps(a, shuf);
    shuf = _mm_movehl_ps(shuf, sums);
    sums = _mm_add_ss(sums, shuf);
    return _mm_shuffle_ps(sums, sums, _MM_SHUFFLE(0, 0, 0, 0));
}

// Transpose 4 poly_float (each is a row, we want columns as rows)
// Uses SSE _MM_TRANSPOSE4_PS
inline void poly_transpose4(poly_float& row0, poly_float& row1, poly_float& row2, poly_float& row3) {
    _MM_TRANSPOSE4_PS(row0, row1, row2, row3);
}

// Vital-compatible compactFirstVoices: interleaves two poly_floats
// Input: one = [a0, a1, a2, a3], two = [b0, b1, b2, b3]
// Output: [a0, b0, a1, b1]
inline poly_float compactFirstVoices(poly_float one, poly_float two) {
    return _mm_shuffle_ps(one, two, _MM_SHUFFLE(1, 0, 1, 0));
}

// Vital-compatible swapInner (for sumSplitAudio)
// Swaps inner lanes: [a0, a1, a2, a3] -> [a1, a0, a3, a2]
inline poly_float swapInner(poly_float value) {
    return _mm_shuffle_ps(value, value, _MM_SHUFFLE(2, 3, 0, 1));
}

// Copy buffer utility
inline void copyBuffer(poly_float* dest, const poly_float* src, int num_samples) {
    for (int i = 0; i < num_samples; ++i) {
        dest[i] = src[i];
    }
}

// Check if all lanes contain finite values
inline bool isContained(poly_float v) {
    alignas(16) float tmp[4];
    _mm_store_ps(tmp, v);
    for (int i = 0; i < 4; ++i) {
        if (!std::isfinite(tmp[i])) return false;
    }
    return true;
}

// Mod function: value - floor(value)
inline poly_float mod(poly_float value) {
    return poly_sub(value, poly_floor(value));
}

// Round function: floor(value + 0.5f)
inline poly_float round(poly_float value) {
    return poly_floor(poly_add(value, poly_splat(0.5f)));
}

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