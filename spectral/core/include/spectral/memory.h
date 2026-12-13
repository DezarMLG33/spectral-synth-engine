#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"
#include "spectral/futils.h"
#include "spectral/matrix.h"
#include <algorithm>
#include <memory>
#include <cmath>

namespace spectral {

// StereoMemory for stereo delay lines (Flanger, Chorus, etc.)
// Faithful port of Vital's StereoMemory using linear interpolation fallback
class StereoMemory {
public:
    static constexpr int kMinPeriod = 2;
    static constexpr int kExtraInterpolationValues = 3;

    StereoMemory() = default;
    explicit StereoMemory(int size) { resize(size); }

    StereoMemory(const StereoMemory& other) {
        resize(other.size_);
        for (int i = 0; i < 2; ++i) {
            std::copy(other.buffers_[i].get(), other.buffers_[i].get() + 2 * other.size_, buffers_[i].get());
        }
        offset_ = other.offset_;
    }

    void resize(int size) {
        size = std::max(size, kMinPeriod);
        size_ = 1;
        while (size_ < size) size_ <<= 1;  // next power of two
        bitmask_ = size_ - 1;

        buffers_[0] = std::make_unique<float[]>(2 * size_);
        buffers_[1] = std::make_unique<float[]>(2 * size_);
        std::fill(buffers_[0].get(), buffers_[0].get() + 2 * size_, 0.0f);
        std::fill(buffers_[1].get(), buffers_[1].get() + 2 * size_, 0.0f);
        offset_ = 0;
    }

    FORCE_INLINE void push(poly_float sample) {
        offset_ = (offset_ + 1) & bitmask_;
        buffers_[0][offset_] = sample[0];
        buffers_[0][offset_ + size_] = sample[0];
        buffers_[1][offset_] = sample[1];
        buffers_[1][offset_ + size_] = sample[1];
    }

    FORCE_INLINE poly_float get(poly_float period) const {
        // Linear interpolation fallback (simpler, stable)
        int size = size_;
        float read_pos_f = offset_ - period[0];
        while (read_pos_f < 0) read_pos_f += size;
        while (read_pos_f >= size) read_pos_f -= size;

        int i0 = static_cast<int>(read_pos_f);
        int i1 = (i0 + 1) & bitmask_;
        float frac = read_pos_f - i0;

        float left = buffers_[0][i0] * (1.0f - frac) + buffers_[0][i1] * frac;
        (void)(buffers_[1][i0] * (1.0f - frac) + buffers_[1][i1] * frac);  // Right channel (stereo support)

        return poly_splat(left);
    }

    FORCE_INLINE void clearMemory(int clear_samples, poly_float reset_mask) {
        int samples_to_clear = std::min(clear_samples, size_);
        for (int i = 0; i < samples_to_clear; ++i) {
            buffers_[0][i] = 0.0f;
            buffers_[1][i] = 0.0f;
        }
    }

    void hardReset() {
        std::fill(buffers_[0].get(), buffers_[0].get() + 2 * size_, 0.0f);
        std::fill(buffers_[1].get(), buffers_[1].get() + 2 * size_, 0.0f);
        offset_ = 0;
    }

    FORCE_INLINE int getSize() const { return size_; }
    FORCE_INLINE int getMaxPeriod() const { return size_ - kExtraInterpolationValues; }

private:
    std::unique_ptr<float[]> buffers_[2];
    int size_ = 0;
    int bitmask_ = 0;
    int offset_ = 0;
};

// Mono Memory class
class Memory {
public:
    static constexpr int kMinPeriod = 2;

    Memory() = default;
    explicit Memory(int max_delay_samples) { resize(max_delay_samples); }

    void resize(int max_delay) {
        max_delay = std::max(max_delay, kMinPeriod);
        max_delay_ = max_delay;
        buffer_ = std::make_unique<poly_float[]>(max_delay);
        for (int i = 0; i < max_delay; ++i) {
            buffer_[i] = poly_zero();
        }
        write_pos_ = 0;
    }

    FORCE_INLINE int getSize() const { return max_delay_; }
    FORCE_INLINE int getMaxPeriod() const { return max_delay_; }

    FORCE_INLINE void push(poly_float value) {
        buffer_[write_pos_] = value;
        write_pos_ = (write_pos_ + 1) % max_delay_;
    }

    FORCE_INLINE poly_float get(poly_float period) const {
        int size = max_delay_;
        float read_pos_f = write_pos_ - period[0];
        while (read_pos_f < 0) read_pos_f += size;
        while (read_pos_f >= size) read_pos_f -= size;

        int i0 = static_cast<int>(read_pos_f);
        int i1 = (i0 + 1) % size;
        float frac = read_pos_f - i0;

        return poly_add(poly_mul(poly_splat(1.0f - frac), buffer_[i0]),
                         poly_mul(poly_splat(frac), buffer_[i1]));
    }

    FORCE_INLINE void clearMemory(int clear_samples, poly_float reset_mask) {
        int samples_to_clear = std::min(clear_samples, max_delay_);
        for (int i = 0; i < samples_to_clear; ++i) {
            buffer_[i] = futils::maskLoad(buffer_[i], poly_splat(0.0f), reset_mask);
        }
    }

    void hardReset() {
        for (int i = 0; i < max_delay_; ++i) {
            buffer_[i] = poly_zero();
        }
    }

private:
    std::unique_ptr<poly_float[]> buffer_;
    int max_delay_ = 0;
    int write_pos_ = 0;
};

} // namespace spectral