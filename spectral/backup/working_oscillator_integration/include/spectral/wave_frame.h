#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"
#include "spectral/synth_constants.h"
#include <array>
#include <algorithm>

namespace spectral {

struct WaveFrame {
    std::array<float, kWaveformSize> samples;
    std::array<float, kNumHarmonics> frequency_amplitudes;
    float phase = 0.0f;
    float gain  = 1.0f;

    WaveFrame() {
        samples.fill(0.0f);
        frequency_amplitudes.fill(0.0f);
    }

    void clear() {
        samples.fill(0.0f);
        frequency_amplitudes.fill(0.0f);
    }

    void computeFrequencyAmplitudes();
    
    float* data() { return samples.data(); }
    const float* data() const { return samples.data(); }
};

class PredefinedWaveFrames {
public:
    enum Waveform : int {
        kSin = 0, kSaturatedSin = 1, kTriangle = 2,
        kSquare = 3, kPulse = 4, kSaw = 5, kNumShapes
    };

    static constexpr int kNumShapesValue = kNumShapes;

    static const WaveFrame* getWaveFrame(Waveform wf);
    static void generateWaveform(Waveform wf, float* buffer, int size);

private:
    // Use function-local statics to avoid static initialization order issues
    static WaveFrame* getInstances();
    static bool* getInitialized();
};

namespace wave_frame_utils {

FORCE_INLINE void lerpFrames(const WaveFrame& a, const WaveFrame& b, float t,
                             float* out, int size = kWaveformSize) {
    float inv_t = 1.0f - t;
    for (int i = 0; i < size; ++i) {
        out[i] = a.samples[i] * inv_t + b.samples[i] * t;
    }
}

float distortPhase(float phase, float amount, float spread,
                   int distortion_type, float distortion_phase);

} // namespace wave_frame_utils

} // namespace spectral