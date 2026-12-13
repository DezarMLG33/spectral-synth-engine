#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"

namespace spectral {

// Original non-templated version for backward compatibility
struct OnePoleFilter {
    poly_float state[4] = {poly_zero(), poly_zero(), poly_zero(), poly_zero()};
    float coeff = 0.0f;

    FORCE_INLINE void setCoeff(float c) { coeff = clamp(c, 0.0f, 1.0f); }

    FORCE_INLINE poly_float processLP(poly_float x, int lane) {
        poly_float y = poly_add(poly_mul(poly_splat(coeff), x),
                                 poly_mul(poly_splat(1.0f - coeff), state[lane]));
        state[lane] = y;
        return y;
    }

    FORCE_INLINE poly_float processHP(poly_float x, int lane) {
        poly_float lp = processLP(x, lane);
        return poly_sub(x, lp);
    }

    FORCE_INLINE void reset() {
        for (int i = 0; i < 4; ++i) state[i] = poly_zero();
    }
};

// Templated version for CombFilter (matches Vital's OnePoleFilter<>)
template<int N = 4>
struct OnePoleFilterT {
    poly_float state[N] = {poly_zero()};
    float coeff = 0.0f;

    FORCE_INLINE void setCoeff(float c) { coeff = clamp(c, 0.0f, 1.0f); }

    FORCE_INLINE poly_float tickBasic(poly_float x) {
        poly_float y = poly_add(poly_mul(poly_splat(coeff), x),
                                 poly_mul(poly_splat(1.0f - coeff), state[0]));
        state[0] = y;
        return y;
    }

    // Overload with explicit coefficient (for time-varying coefficients)
    FORCE_INLINE poly_float tickBasic(poly_float x, poly_float c) {
        poly_float y = poly_add(poly_mul(c, x),
                                 poly_mul(poly_sub(poly_splat(1.0f), c), state[0]));
        state[0] = y;
        return y;
    }

    FORCE_INLINE poly_float getNextState() const {
        return state[0];
    }

    FORCE_INLINE poly_float getCurrentState() const {
        return state[0];
    }

    FORCE_INLINE void reset() {
        for (int i = 0; i < N; ++i) state[i] = poly_zero();
    }

    FORCE_INLINE void hardReset() {
        reset();
    }

    static FORCE_INLINE float computeCoefficient(float frequency, float sample_rate) {
        static constexpr float kMaxRatio = 0.499f;
        float ratio = frequency / sample_rate;
        return std::tan(std::min(kMaxRatio, ratio) * 3.1415926535897932384626433832795f);
    }

    static FORCE_INLINE poly_float computeCoefficient(poly_float frequency, float sample_rate) {
        return poly_make(
            computeCoefficient(poly_get_lane(frequency, 3), sample_rate),
            computeCoefficient(poly_get_lane(frequency, 2), sample_rate),
            computeCoefficient(poly_get_lane(frequency, 1), sample_rate),
            computeCoefficient(poly_get_lane(frequency, 0), sample_rate)
        );
    }
};

} // namespace spectral