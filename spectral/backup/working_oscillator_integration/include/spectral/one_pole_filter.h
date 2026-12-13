#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"

namespace spectral {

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

    void reset() {
        for (int i = 0; i < 4; ++i) state[i] = poly_zero();
    }
};

} // namespace spectral