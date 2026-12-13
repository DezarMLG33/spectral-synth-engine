#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"

namespace spectral {

struct matrix {
    poly_float row0, row1, row2, row3;

    matrix() { }
    matrix(poly_float r0, poly_float r1, poly_float r2, poly_float r3) :
      row0(r0), row1(r1), row2(r2), row3(r3) { }

    FORCE_INLINE void transpose() {
        _MM_TRANSPOSE4_PS(row0, row1, row2, row3);
    }

    FORCE_INLINE void interpolateColumns(const matrix& other, poly_float t) {
        row0 = poly_mul_add(row0, poly_sub(other.row0, row0), t);
        row1 = poly_mul_add(row1, poly_sub(other.row1, row1), t);
        row2 = poly_mul_add(row2, poly_sub(other.row2, row2), t);
        row3 = poly_mul_add(row3, poly_sub(other.row3, row3), t);
    }

    FORCE_INLINE void interpolateRows(const matrix& other, poly_float t) {
        row0 = poly_mul_add(row0, poly_sub(other.row0, row0), poly_splat(t[0]));
        row1 = poly_mul_add(row1, poly_sub(other.row1, row1), poly_splat(t[1]));
        row2 = poly_mul_add(row2, poly_sub(other.row2, row2), poly_splat(t[2]));
        row3 = poly_mul_add(row3, poly_sub(other.row3, row3), poly_splat(t[3]));
    }

    FORCE_INLINE poly_float sumRows() {
        return poly_add(poly_add(row0, row1), poly_add(row2, row3));
    }

    FORCE_INLINE poly_float multiplyAndSumRows(const matrix& other) const {
        poly_float row01 = poly_mul_add(poly_mul(row0, other.row0), row1, other.row1);
        poly_float row012 = poly_mul_add(row01, row2, other.row2);
        return poly_mul_add(row012, row3, other.row3);
    }
};

// ─── Polynomial interpolation matrix (Vital-compatible) ───
FORCE_INLINE matrix getPolynomialInterpolationMatrix(poly_float t_from) {
    // Lagrange cubic interpolation coefficients
    static constexpr float kMultPrev = -1.0f / 6.0f;
    static constexpr float kMultFrom =  1.0f / 2.0f;
    static constexpr float kMultTo   = -1.0f / 2.0f;
    static constexpr float kMultNext =  1.0f / 6.0f;

    poly_float t_prev = poly_add(t_from, poly_splat(1.0f));
    poly_float t_to   = poly_sub(t_from, poly_splat(1.0f));
    poly_float t_next = poly_sub(t_from, poly_splat(2.0f));

    poly_float t_prev_from = poly_mul(t_prev, t_from);
    poly_float t_to_next   = poly_mul(t_to, t_next);

    return matrix(
        poly_mul(poly_mul(t_from, t_to_next), poly_splat(kMultPrev)),
        poly_mul(poly_mul(t_prev, t_to_next), poly_splat(kMultFrom)),
        poly_mul(poly_mul(t_prev_from, t_next), poly_splat(kMultTo)),
        poly_mul(poly_mul(t_prev_from, t_to), poly_splat(kMultNext))
    );
}

} // namespace spectral
