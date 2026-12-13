#include "spectral/sample_source.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

void SampleSource::init() {}

void SampleSource::loadSample(const float* data, int num_frames, int channels, float sample_rate) {
    sample_frames = num_frames;
    sample_channels = channels;
    sample_sr = sample_rate;

    sample_data_l.resize(num_frames);
    if (channels == 1) {
        for (int i = 0; i < num_frames; ++i) sample_data_l[i] = data[i];
    } else {
        for (int i = 0; i < num_frames; ++i) sample_data_l[i] = data[i * 2];
    }

    if (channels == 2) {
        sample_data_r.resize(num_frames);
        for (int i = 0; i < num_frames; ++i) sample_data_r[i] = data[i * 2 + 1];
    } else {
        sample_data_r = sample_data_l;
    }
}

void SampleSource::clear() {
    sample_data_l.clear();
    sample_data_r.clear();
    sample_frames = 0;
}

void SampleSource::process(const poly_float* pitch_mod, poly_float* output, int num_frames) {
    if (!on || sample_frames == 0) {
        for (int f = 0; f < num_frames; ++f) output[f] = poly_zero();
        return;
    }

    // Simplified - just output zero for now
    for (int f = 0; f < num_frames; ++f) output[f] = poly_zero();
}

} // namespace spectral