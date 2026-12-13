#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"
#include "spectral/matrix.h"
#include <cstddef>

namespace spectral {

FORCE_INLINE poly_float toPolyFloatFromUnaligned(const float* unaligned) {
    return poly_loadu(unaligned);
}

FORCE_INLINE matrix getCatmullInterpolationMatrix(poly_float t) {
    poly_float half_t = poly_mul(t, poly_splat(0.5f));
    poly_float half_t2 = poly_mul(t, half_t);
    poly_float half_t3 = poly_mul(half_t2, t);
    poly_float half_three_t3 = poly_mul(half_t3, poly_splat(3.0f));

    return matrix(
        poly_sub(poly_sub(poly_mul(half_t2, poly_splat(2.0f)), half_t3), half_t),
        poly_add(poly_mul_sub(half_three_t3, half_t2, poly_splat(5.0f)), poly_splat(1.0f)),
        poly_sub(poly_mul_add(half_t, half_t2, poly_splat(4.0f)), half_three_t3),
        poly_sub(half_t3, half_t2)
    );
}

FORCE_INLINE matrix getValueMatrix(const float* buffer, poly_int indices) {
    int32_t idx[4];
    poly_int_store(idx, indices);
    return matrix(toPolyFloatFromUnaligned(buffer + idx[0]),
                  toPolyFloatFromUnaligned(buffer + idx[1]),
                  toPolyFloatFromUnaligned(buffer + idx[2]),
                  toPolyFloatFromUnaligned(buffer + idx[3]));
}

FORCE_INLINE matrix getValueMatrix(const mono_float* const* buffers, poly_int indices) {
    int32_t idx[4];
    poly_int_store(idx, indices);
    return matrix(toPolyFloatFromUnaligned(buffers[0] + idx[0]),
                  toPolyFloatFromUnaligned(buffers[1] + idx[1]),
                  toPolyFloatFromUnaligned(buffers[2] + idx[2]),
                  toPolyFloatFromUnaligned(buffers[3] + idx[3]));
}

FORCE_INLINE matrix getLinearInterpolationMatrix(poly_float t) {
    return matrix(poly_zero(), poly_sub(poly_splat(1.0f), t), t, poly_zero());
}

template<float(*function)(float), size_t resolution>
class OneDimLookup {
    static constexpr int kExtraValues = 4;
public:
    OneDimLookup(float scale = 1.0f) {
        scale_ = static_cast<float>(resolution) / scale;
        for (size_t i = 0; i < resolution + kExtraValues; ++i) {
            float t = (static_cast<float>(i) - 1.0f) / (static_cast<float>(resolution) - 1.0f);
            lookup_[i] = function(t * scale);
        }
    }

    ~OneDimLookup() = default;

    FORCE_INLINE poly_float cubicLookup(poly_float value) const {
        poly_float boost = poly_mul(value, poly_splat(scale_));
        poly_int indices = poly_int_clamp(poly_to_int(boost), 0, static_cast<int>(resolution));
        poly_float t = poly_sub(boost, poly_to_float(indices));

        matrix interpolation_matrix = getCatmullInterpolationMatrix(t);
        matrix value_matrix = getValueMatrix(lookup_, indices);
        value_matrix.transpose();

        return interpolation_matrix.multiplyAndSumRows(value_matrix);
    }

    FORCE_INLINE float getScale() const { return scale_; }
    FORCE_INLINE const float* getLookup() const { return lookup_; }

private:
    float lookup_[resolution + kExtraValues];
    float scale_;
};

} // namespace spectral
