#pragma once

#include "spectral/poly_values.h"

namespace spectral {

struct FilterState {
    enum Style {
        k12Db = 0,
        k24Db = 1,
        kNotchPassSwap = 2,
        kDualNotchBand = 3,
        kBandPeakNotch = 4,
        kShelving = 5,
        kNumStyles
    };

    FilterState() :
        midi_cutoff(poly_splat(1.0f)),
        midi_cutoff_buffer(nullptr),
        resonance_percent(poly_zero()),
        drive(poly_splat(1.0f)),
        drive_percent(poly_zero()),
        gain(poly_zero()),
        style(k12Db),
        pass_blend(poly_zero()),
        interpolate_x(poly_splat(0.5f)),
        interpolate_y(poly_splat(0.5f)),
        transpose(poly_zero()) {}

    poly_float midi_cutoff;
    const poly_float* midi_cutoff_buffer;
    poly_float resonance_percent;
    poly_float drive;
    poly_float drive_percent;
    poly_float gain;
    int style;
    poly_float pass_blend;
    poly_float interpolate_x;
    poly_float interpolate_y;
    poly_float transpose;
};

} // namespace spectral
