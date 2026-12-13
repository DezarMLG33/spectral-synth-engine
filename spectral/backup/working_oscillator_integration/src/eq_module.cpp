#include "spectral/eq_module.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

void EQModule::processEffect(const poly_float* input, poly_float* output, int num_frames) {
    // Configure filters
    low_band.setFilterModel(FilterModel::kAnalog);
    low_band.setStyle(low_type == 0 ? SvfStyle::kLowpass : SvfStyle::kLowpass);
    low_band.setCutoff(low_freq);
    low_band.setResonance(0.707f);
    low_band.setDrive(1.0f);

    mid_band.setFilterModel(FilterModel::kAnalog);
    mid_band.setStyle(SvfStyle::kBandpass);
    mid_band.setCutoff(mid_freq);
    mid_band.setResonance(mid_q);
    mid_band.setDrive(1.0f);

    high_band.setFilterModel(FilterModel::kAnalog);
    high_band.setStyle(high_type == 0 ? SvfStyle::kHighpass : SvfStyle::kHighpass);
    high_band.setCutoff(high_freq);
    high_band.setResonance(0.707f);
    high_band.setDrive(1.0f);

    float low_gain = std::pow(10.0f, low_gain_db * 0.05f);
    float mid_gain = std::pow(10.0f, mid_gain_db * 0.05f);
    float high_gain = std::pow(10.0f, high_gain_db * 0.05f);

    // Process each band
    std::vector<poly_float> low_buf(num_frames), mid_buf(num_frames), high_buf(num_frames);

    low_band.process(input, low_buf.data(), num_frames, 69.0f, 0.0f, 0.0f);
    mid_band.process(input, mid_buf.data(), num_frames, 69.0f, 0.0f, 0.0f);
    high_band.process(input, high_buf.data(), num_frames, 69.0f, 0.0f, 0.0f);

    for (int f = 0; f < num_frames; ++f) {
        poly_float low = poly_mul(low_buf[f], poly_splat(low_gain));
        poly_float mid = poly_mul(mid_buf[f], poly_splat(mid_gain));
        poly_float high = poly_mul(high_buf[f], poly_splat(high_gain));

        output[f] = poly_add(poly_add(low, mid), high);
    }
}

} // namespace spectral