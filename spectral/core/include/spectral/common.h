#pragma once

#include <cstdint>
#include <cstddef>
#include <cmath>
#include <cassert>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace spectral {

using mono_float = float;
using mono_int   = int32_t;

#ifndef VITAL_ASSERT
#if defined(NDEBUG)
#define VITAL_ASSERT(x) ((void)0)
#else
#define VITAL_ASSERT(x) assert(x)
#endif
#endif

#if defined(_MSC_VER)
#define FORCE_INLINE __forceinline
#elif defined(__GNUC__)
#define FORCE_INLINE __attribute__((always_inline)) inline
#else
#define FORCE_INLINE inline
#endif

template <typename T>
FORCE_INLINE T clamp(T v, T lo, T hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

FORCE_INLINE float lerp(float a, float b, float t) {
    return a + t * (b - a);
}

inline void setupDenormalGuard() {
#if defined(_MSC_VER)
    _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
    _MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);
#elif defined(__GNUC__) && defined(__SSE__)
    // GCC/Clang with SSE - use inline asm to set mxcsr
    unsigned int mxcsr = 0;
    __asm__("stmxcsr %0" : "=m"(mxcsr));
    mxcsr |= 0x8040; // Flush-to-zero (bit 15) | Denormals-are-zero (bit 6)
    __asm__("ldmxcsr %0" : : "m"(mxcsr));
#else
    // Fallback: no denormal guard available
#endif
}

FORCE_INLINE float fast_exp(float x) {
    x = 1.0f + x * 0.000244140625f;
    x *= x; x *= x; x *= x; x *= x;
    x *= x; x *= x; x *= x; x *= x;
    return x;
}

FORCE_INLINE float fast_log(float x) {
    int exp;
    float mant = std::frexp(x, &exp);
    float y = (mant - 0.66666667f) * 1.44269504f;
    return (exp + y) * 0.69314718f;
}

FORCE_INLINE float fast_pow(float x, float y) {
    return fast_exp(y * fast_log(x));
}

FORCE_INLINE float midiToFrequency(float midi_note) {
    return 440.0f * std::pow(2.0f, (midi_note - 69.0f) / 12.0f);
}

FORCE_INLINE float frequencyToMidi(float freq) {
    return 69.0f + 12.0f * std::log2(freq / 440.0f);
}

FORCE_INLINE float semitonesToRatio(float semitones) {
    return std::pow(2.0f, semitones / 12.0f);
}

FORCE_INLINE float ratioToSemitones(float ratio) {
    return 12.0f * std::log2(ratio);
}

FORCE_INLINE float dbToGain(float db) {
    return std::pow(10.0f, db * 0.05f);
}

FORCE_INLINE float gainToDb(float gain) {
    return 20.0f * std::log10(std::max(gain, 1e-10f));
}

FORCE_INLINE float wrapPhase(float phase) {
    phase -= std::floor(phase);
    return phase;
}

} // namespace spectral