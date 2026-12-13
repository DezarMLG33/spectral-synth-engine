#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"
#include <algorithm>

namespace spectral {

class StereoMemory {
public:
    StereoMemory() = default;
    explicit StereoMemory(int max_delay_samples) { resize(max_delay_samples); }

    void resize(int max_delay) {
        max_delay = std::max(max_delay, 1);
        max_delay_ = max_delay;
        buffer_l = make_aligned_unique<poly_float>(max_delay);
        buffer_r = make_aligned_unique<poly_float>(max_delay);
        for (int i = 0; i < max_delay; ++i) {
            buffer_l[i] = poly_zero();
            buffer_r[i] = poly_zero();
        }
        write_pos = 0;
    }

    FORCE_INLINE void write(poly_float l, poly_float r) {
        buffer_l[write_pos] = l;
        buffer_r[write_pos] = r;
        write_pos = (write_pos + 1) % max_delay_;
    }

    FORCE_INLINE void read(float delay_samples, poly_float& out_l, poly_float& out_r) const {
        int size = max_delay_;
        float read_pos_f = write_pos - delay_samples;
        while (read_pos_f < 0) read_pos_f += size;
        while (read_pos_f >= size) read_pos_f -= size;

        int i0 = static_cast<int>(read_pos_f);
        int i1 = (i0 + 1) % size;
        float frac = read_pos_f - i0;

        out_l = poly_add(poly_mul(poly_splat(1.0f - frac), buffer_l[i0]),
                         poly_mul(poly_splat(frac), buffer_l[i1]));
        out_r = poly_add(poly_mul(poly_splat(1.0f - frac), buffer_r[i0]),
                         poly_mul(poly_splat(frac), buffer_r[i1]));
    }

    void clear() {
        for (int i = 0; i < max_delay_; ++i) {
            buffer_l[i] = poly_zero();
            buffer_r[i] = poly_zero();
        }
    }

private:
    aligned_unique_ptr<poly_float[]> buffer_l, buffer_r;
    int max_delay_ = 0;
    int write_pos = 0;
};

} // namespace spectral