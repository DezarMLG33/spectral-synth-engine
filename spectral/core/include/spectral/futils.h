#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

namespace futils {

static constexpr float kPi = 3.1415926535897932384626433832795f;
static constexpr float kMinNyquistMult = 0.45351473923f;
static constexpr int kMidiTrackCenter = 60;
static constexpr float kMidi0Frequency = 8.1757989156f;
static constexpr int kNotesPerOctave = 12;
static constexpr int kCentsPerNote = 100;
static constexpr int kCentsPerOctave = kNotesPerOctave * kCentsPerNote;

static constexpr float kLogOf2 = 0.69314718056f;
static constexpr float kInvLogOf2 = 1.44269504089f;
static constexpr float kDbGainConversionMult = 20.0f;
static constexpr float kDbMagnitudeConversionMult = 1.0f / 6.02059991329f;
static constexpr float kExpConversionMult = kInvLogOf2;
static constexpr float kLogConversionMult = kLogOf2;

FORCE_INLINE poly_float exp2(poly_float exponent) {
    static constexpr float kCoefficient0 = 1.0f;
    static constexpr float kCoefficient1 = 16970.0f / 24483.0f;
    static constexpr float kCoefficient2 = 1960.0f / 8161.0f;
    static constexpr float kCoefficient3 = 1360.0f / 24483.0f;
    static constexpr float kCoefficient4 = 80.0f / 8161.0f;
    static constexpr float kCoefficient5 = 32.0f / 24483.0f;

    poly_int integer = poly_round_to_int(exponent);
    poly_float t = poly_sub(exponent, poly_to_float(integer));
    poly_float int_pow = poly_pow2_to_float(integer);

    poly_float cubic = poly_add(
        poly_mul(t, poly_add(
            poly_mul(t, poly_add(poly_mul(t, poly_splat(kCoefficient5)), poly_splat(kCoefficient4))),
            poly_splat(kCoefficient3))),
        poly_splat(kCoefficient2));
    poly_float interpolate = poly_add(
        poly_mul(t, poly_add(poly_mul(t, cubic), poly_splat(kCoefficient1))),
        poly_splat(kCoefficient0));
    return poly_mul(int_pow, interpolate);
}

FORCE_INLINE poly_float log2(poly_float value) {
    static constexpr float kCoefficient0 = -1819.0f / 651.0f;
    static constexpr float kCoefficient1 = 5.0f;
    static constexpr float kCoefficient2 = -10.0f / 3.0f;
    static constexpr float kCoefficient3 = 10.0f / 7.0f;
    static constexpr float kCoefficient4 = -1.0f / 3.0f;
    static constexpr float kCoefficient5 = 1.0f / 31.0f;

    poly_int floored_log2 = _mm_sub_epi32(poly_shift_right<23>(poly_reinterpret_int(value)), poly_int_splat(0x7f));
    poly_float mantissa_mask = poly_reinterpret_float(poly_int_splat(0x7fffff));
    poly_float exp_one = poly_reinterpret_float(poly_int_splat(0x7f << 23));
    poly_float t = poly_or(poly_and(value, mantissa_mask), exp_one);

    poly_float cubic = poly_add(
        poly_mul(t, poly_add(
            poly_mul(t, poly_add(poly_mul(t, poly_splat(kCoefficient5)), poly_splat(kCoefficient4))),
            poly_splat(kCoefficient3))),
        poly_splat(kCoefficient2));
    poly_float interpolate = poly_add(
        poly_mul(t, poly_add(poly_mul(t, cubic), poly_splat(kCoefficient1))),
        poly_splat(kCoefficient0));
    return poly_add(poly_to_float(floored_log2), interpolate);
}

FORCE_INLINE poly_float exp(poly_float exponent) {
    return exp2(poly_mul(exponent, poly_splat(kExpConversionMult)));
}

FORCE_INLINE poly_float exp_half(poly_float exponent) {
    return exp(poly_mul(exponent, poly_splat(0.5f)));
}

FORCE_INLINE poly_float log(poly_float value) {
    return poly_mul(log2(value), poly_splat(kLogConversionMult));
}

FORCE_INLINE poly_float pow(poly_float base, poly_float exponent) {
    return exp2(poly_mul(log2(base), exponent));
}

FORCE_INLINE poly_float midiOffsetToRatio(poly_float note_offset) {
    return exp2(poly_mul(note_offset, poly_splat(1.0f / kNotesPerOctave)));
}

FORCE_INLINE poly_float midiNoteToFrequency(poly_float note) {
    return poly_mul(midiOffsetToRatio(note), poly_splat(kMidi0Frequency));
}

FORCE_INLINE poly_float dbToMagnitude(poly_float decibels) {
    return exp2(poly_mul(decibels, poly_splat(kDbMagnitudeConversionMult)));
}

FORCE_INLINE poly_float magnitudeToDb(poly_float magnitude) {
    return poly_mul(log2(magnitude), poly_splat(kDbGainConversionMult));
}

// Rational polynomial tanh (Vital's exact coefficients)
FORCE_INLINE poly_float tanh(poly_float value) {
    poly_float abs_value = poly_abs(value);
    poly_float square = poly_mul(value, value);

    poly_float part_num1 = poly_mul_add(poly_splat(0.893229853513558f), abs_value, poly_splat(0.821226666969744f));
    poly_float part_num2 = poly_mul_add(poly_splat(2.45550750702956f), square, part_num1);
    poly_float num = poly_mul(value, poly_mul_add(part_num2, abs_value, poly_splat(2.45550750702956f)));

    poly_float part_den = poly_abs(poly_mul_add(value, poly_mul(abs_value, poly_splat(0.814642734961073f)), value));
    poly_float den = poly_mul_add(poly_splat(2.44506634652299f), part_den, poly_add(square, poly_splat(2.44506634652299f)));
    return poly_div(num, den);
}

FORCE_INLINE poly_float hardTanh(poly_float value) {
    static constexpr float kHardnessConstant = 0.66f;
    static constexpr float kHardnessConstantInv = 1.0f - kHardnessConstant;
    static constexpr float kHardnessConstantInvRec = 1.0f / kHardnessConstantInv;

    poly_float clamped = poly_max(poly_min(value, poly_splat(kHardnessConstant)), poly_splat(-kHardnessConstant));
    poly_float excess = poly_mul(poly_sub(value, clamped), poly_splat(kHardnessConstantInvRec));
    return poly_mul_add(clamped, tanh(excess), poly_splat(kHardnessConstantInv));
}

FORCE_INLINE poly_float sqrt(poly_float value) {
    return poly_sqrt(value);
}

FORCE_INLINE poly_float ratioToMidiTranspose(poly_float ratio) {
    return poly_mul(log(ratio), poly_splat(kInvLogOf2 * kNotesPerOctave));
}

FORCE_INLINE poly_float frequencyToMidiNote(poly_float freq) {
    return poly_mul(log(poly_div(freq, poly_splat(kMidi0Frequency))), poly_splat(kInvLogOf2 * kNotesPerOctave));
}

// Utility functions
FORCE_INLINE poly_float abs(poly_float value) {
    return poly_abs(value);
}

FORCE_INLINE poly_float max(poly_float a, poly_float b) {
    return poly_max(a, b);
}
FORCE_INLINE poly_float max(poly_float a, float b) {
    return poly_max(a, poly_splat(b));
}
FORCE_INLINE poly_float max(float a, poly_float b) {
    return poly_max(poly_splat(a), b);
}

FORCE_INLINE poly_float min(poly_float a, poly_float b) {
    return poly_min(a, b);
}
FORCE_INLINE poly_float min(poly_float a, float b) {
    return poly_min(a, poly_splat(b));
}
FORCE_INLINE poly_float min(float a, poly_float b) {
    return poly_min(poly_splat(a), b);
}

FORCE_INLINE poly_float clamp(poly_float value, poly_float min_val, poly_float max_val) {
    return max(min_val, min(value, max_val));
}
FORCE_INLINE poly_float clamp(poly_float value, float min_val, float max_val) {
    return max(poly_splat(min_val), min(value, poly_splat(max_val)));
}
FORCE_INLINE poly_float clamp(poly_float value, poly_float min_val, float max_val) {
    return max(min_val, min(value, poly_splat(max_val)));
}
FORCE_INLINE poly_float clamp(poly_float value, float min_val, poly_float max_val) {
    return max(poly_splat(min_val), min(value, max_val));
}

FORCE_INLINE poly_float interpolate(poly_float a, poly_float b, poly_float t) {
    return poly_add(a, poly_mul(poly_sub(b, a), t));
}

FORCE_INLINE poly_float mulAdd(poly_float a, poly_float b, poly_float c) {
    return poly_add(poly_mul(a, b), c);
}

// Fast cos/sin for poly_float using polynomial approximation
FORCE_INLINE poly_float cos(poly_float x) {
    // Reduce to [-pi, pi]
    x = poly_mul(x, poly_splat(0.15915494309189533576f)); // 1/(2*pi)
    x = poly_sub(x, poly_to_float(poly_round_to_int(x)));
    x = poly_mul(x, poly_splat(6.28318530717958647692f)); // 2*pi
    
    poly_float x2 = poly_mul(x, x);
    // cos(x) ≈ 1 - x^2/2! + x^4/4! - x^6/6!
    static constexpr float kCosC0 = 1.0f;
    static constexpr float kCosC2 = -0.5f;
    static constexpr float kCosC4 = 1.0f / 24.0f;
    static constexpr float kCosC6 = -1.0f / 720.0f;
    
    poly_float result = poly_splat(kCosC0);
    result = poly_add(result, poly_mul(x2, poly_splat(kCosC2)));
    result = poly_add(result, poly_mul(poly_mul(x2, x2), poly_splat(kCosC4)));
    result = poly_add(result, poly_mul(poly_mul(poly_mul(x2, x2), x2), poly_splat(kCosC6)));
    return result;
}

FORCE_INLINE poly_float sin(poly_float x) {
    // sin(x) = cos(x - pi/2)
    return cos(poly_sub(x, poly_splat(1.57079632679489661923f)));
}

// Equal-power crossfade functions (constant power panning/crossfade)
FORCE_INLINE poly_float equalPowerFade(poly_float x) {
    // x in [0, 1], returns sin(x * pi/2)
    static constexpr float kHalfPi = 1.57079632679489661923f;
    return sin(poly_mul(x, poly_splat(kHalfPi)));
}

FORCE_INLINE poly_float equalPowerFadeInverse(poly_float x) {
    // x in [0, 1], returns cos(x * pi/2)
    static constexpr float kHalfPi = 1.57079632679489661923f;
    return cos(poly_mul(x, poly_splat(kHalfPi)));
}

// Vital-compatible sin1 function (used in distortion, spectral morph)
FORCE_INLINE poly_float quickSin1(poly_float phase) {
    poly_float adjusted_phase = poly_sub(poly_splat(0.5f), phase);
    return poly_mul(adjusted_phase, poly_mul_add(poly_splat(8.0f), poly_abs(adjusted_phase), poly_splat(-16.0f)));
}

FORCE_INLINE poly_float sin1(poly_float phase) {
    poly_float approx = quickSin1(phase);
    return poly_mul(approx, poly_mul_add(poly_splat(0.776f), poly_abs(approx), poly_splat(0.224f)));
}

FORCE_INLINE poly_float maskLoad(poly_float current, poly_float target, poly_float mask) {
    return poly_add(current, poly_mul(poly_sub(target, current), mask));
}

FORCE_INLINE poly_float lessThan(poly_float a, poly_float b) {
    return poly_lt(a, b);
}

FORCE_INLINE float max(float a, float b) {
    return std::max(a, b);
}

FORCE_INLINE float min(float a, float b) {
    return std::min(a, b);
}

FORCE_INLINE float clamp(float value, float min_val, float max_val) {
    return std::max(min_val, std::min(value, max_val));
}

FORCE_INLINE float interpolate(float a, float b, float t) {
    return a + (b - a) * t;
}

FORCE_INLINE float computeSvfOnePoleFilterCoefficient(float frequency_ratio) {
    static constexpr float kMaxRatio = 0.499f;
    return std::tan(std::min(kMaxRatio, frequency_ratio) * kPi);
}

FORCE_INLINE float exp2(float value) {
    return exp2(poly_splat(value))[0];
}

FORCE_INLINE float log2(float value) {
    return log2(poly_splat(value))[0];
}

FORCE_INLINE float exp(float value) {
    return exp2(value * kExpConversionMult);
}

FORCE_INLINE float log(float value) {
    return log2(value) * kLogConversionMult;
}

FORCE_INLINE float pow(float base, float exponent) {
    return exp2(log2(base) * exponent);
}

FORCE_INLINE float midiOffsetToRatio(float note_offset) {
    return exp2(note_offset * (1.0f / kNotesPerOctave));
}

FORCE_INLINE float midiNoteToFrequency(float note) {
    return midiOffsetToRatio(note) * kMidi0Frequency;
}

FORCE_INLINE float dbToMagnitude(float decibels) {
    return exp2(decibels * kDbMagnitudeConversionMult);
}

FORCE_INLINE float magnitudeToDb(float magnitude) {
    return log2(magnitude) * kDbGainConversionMult;
}

FORCE_INLINE float tanh(float value) {
    float abs_value = std::fabs(value);
    float square = value * value;

    float num = value * (2.45550750702956f + 2.45550750702956f * abs_value +
                         square * (0.893229853513558f + 0.821226666969744f * abs_value));
    float den = 2.44506634652299f + (2.44506634652299f + square) *
                       std::fabs(value + 0.814642734961073f * value * abs_value);
    return num / den;
}

FORCE_INLINE float hardTanh(float value) {
    static constexpr float kHardnessConstant = 0.66f;
    static constexpr float kHardnessConstantInv = 1.0f - kHardnessConstant;
    static constexpr float kHardnessConstantInvRec = 1.0f / kHardnessConstantInv;

    float clamped = std::max(std::min(value, kHardnessConstant), -kHardnessConstant);
    return clamped + tanh((value - clamped) * kHardnessConstantInvRec) * kHardnessConstantInv;
}

FORCE_INLINE float sqrt(float value) {
    return std::sqrt(value);
}

} // namespace futils
} // namespace spectral
