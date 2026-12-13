#include "spectral/wave_frame.h"
#include "spectral/common.h"
#include "spectral/synth_constants.h"
#include <cmath>
#include <algorithm>

namespace spectral {

void WaveFrame::computeFrequencyAmplitudes() {
    constexpr int N = kWaveformSize;
    constexpr int N2 = kNumHarmonics;

    static float in[N];
    for (int i = 0; i < N; ++i) in[i] = samples[i];

    static float out[N2];
    // Simple FFT-like magnitude computation using Goertzel-like approach
    // For simplicity, use basic DFT for first N2 harmonics
    for (int k = 0; k < N2; ++k) {
        float re = 0.0f, im = 0.0f;
        float w = 2.0f * 3.14159265f * k / N;
        for (int n = 0; n < N; ++n) {
            float angle = w * n;
            re += in[n] * std::cos(angle);
            im -= in[n] * std::sin(angle);
        }
        frequency_amplitudes[k] = std::sqrt(re * re + im * im) * 2.0f / N;
    }
}

// Use global static arrays to avoid function-local static init issues
// Pre-allocate WaveFrame objects to avoid new/delete issues
static WaveFrame g_waveframe_objects[PredefinedWaveFrames::kNumShapesValue];
static bool g_waveframe_initialized[PredefinedWaveFrames::kNumShapesValue] = {false};

static WaveFrame* getWaveFrameInstance(int idx) {
    return &g_waveframe_objects[idx];
}

static bool& getWaveFrameInitialized(int idx) {
    return g_waveframe_initialized[idx];
}

const WaveFrame* PredefinedWaveFrames::getWaveFrame(Waveform wf) {
    fprintf(stderr, "getWaveFrame: start\n");
    fflush(stderr);
    int idx = static_cast<int>(wf);
    // VITAL_ASSERT(idx >= 0 && idx < kNumShapes);
    fprintf(stderr, "getWaveFrame: idx=%d\n", idx);
    fflush(stderr);

    bool& initialized = getWaveFrameInitialized(idx);
    fprintf(stderr, "getWaveFrame: got initialized=%d\n", initialized);
    fflush(stderr);

    if (!initialized) {
        fprintf(stderr, "getWaveFrame: initializing WaveFrame\n");
        fflush(stderr);
        WaveFrame* instance = getWaveFrameInstance(idx);
        generateWaveform(wf, instance->samples.data(), kWaveformSize);
        fprintf(stderr, "getWaveFrame: generateWaveform done\n");
        fflush(stderr);
        instance->computeFrequencyAmplitudes();
        fprintf(stderr, "getWaveFrame: computeFrequencyAmplitudes done\n");
        fflush(stderr);
        initialized = true;
    }
    fprintf(stderr, "getWaveFrame: returning\n");
    fflush(stderr);
    return getWaveFrameInstance(idx);
}

void PredefinedWaveFrames::generateWaveform(Waveform wf, float* buffer, int size) {
    const float two_pi = 6.28318530717958647692f;
    float phase_inc = two_pi / size;

    switch (wf) {
        case kSin: {
            float phase = 0.0f;
            for (int i = 0; i < size; ++i) {
                buffer[i] = std::sin(phase);
                phase += phase_inc;
            }
            break;
        }
        case kSaturatedSin: {
            float phase = 0.0f;
            for (int i = 0; i < size; ++i) {
                float s = std::sin(phase);
                buffer[i] = s * (1.5f - 0.5f * s * s);
                phase += phase_inc;
            }
            break;
        }
        case kTriangle: {
            float phase = 0.0f;
            for (int i = 0; i < size; ++i) {
                float tri = 2.0f * std::abs(phase / 3.14159265f - std::floor(phase / 3.14159265f + 0.5f)) - 1.0f;
                buffer[i] = tri;
                phase += phase_inc;
            }
            break;
        }
        case kSquare: {
            float phase = 0.0f;
            for (int i = 0; i < size; ++i) {
                buffer[i] = (phase < 3.14159265f) ? 1.0f : -1.0f;
                phase += phase_inc;
            }
            break;
        }
        case kPulse: {
            float phase = 0.0f;
            for (int i = 0; i < size; ++i) {
                buffer[i] = (phase < 1.57079633f) ? 1.0f : -1.0f;
                phase += phase_inc;
            }
            break;
        }
        case kSaw: {
            float phase = -3.14159265f;
            for (int i = 0; i < size; ++i) {
                buffer[i] = phase / 3.14159265f;
                phase += phase_inc;
            }
            break;
        }
    }

    float dc = 0.0f;
    for (int i = 0; i < size; ++i) dc += buffer[i];
    dc /= size;
    for (int i = 0; i < size; ++i) buffer[i] -= dc;

    float peak = 0.0f;
    for (int i = 0; i < size; ++i) peak = std::max(peak, std::abs(buffer[i]));
    if (peak > 0.0f) {
        float scale = 0.95f / peak;
        for (int i = 0; i < size; ++i) buffer[i] *= scale;
    }
}

namespace wave_frame_utils {

float distortPhase(float phase, float amount, float spread,
                   int distortion_type, float distortion_phase) {
    if (amount <= 0.0f || distortion_type == 0) return phase;

    float pd = phase + distortion_phase;
    pd -= std::floor(pd);

    float out = phase;
    float a = clamp(amount, 0.0f, 1.0f);

    switch (static_cast<OscDistortionType>(distortion_type)) {
        case OscDistortionType::kPhaseDistortion: {
            float p = pd;
            if (p < 0.5f) out = std::pow(2.0f * p, a) * 0.5f;
            else out = 1.0f - std::pow(2.0f * (1.0f - p), a) * 0.5f;
            break;
        }
        case OscDistortionType::kPhaseDistortion2: {
            float p = pd;
            float k = 1.0f + a * 4.0f;
            out = std::pow(p, k) / (std::pow(p, k) + std::pow(1.0f - p, k));
            break;
        }
        case OscDistortionType::kPhaseDistortion3: {
            float p = pd;
            float k = 1.0f + a * 8.0f;
            out = std::sin(p * 3.14159265f * k) * 0.5f + 0.5f;
            break;
        }
        case OscDistortionType::kPhaseDistortion4: {
            float p = pd - 0.5f;
            out = std::atan(p * a * 10.0f) / 3.14159265f + 0.5f;
            break;
        }
        case OscDistortionType::kPhaseDistortionFold: {
            float p = pd * (1.0f + a * 3.0f);
            p -= std::floor(p);
            out = (p < 0.5f) ? p * 2.0f : (1.0f - p) * 2.0f;
            break;
        }
        case OscDistortionType::kPhaseDistortionFold2: {
            float p = pd * (1.0f + a * 5.0f);
            p -= std::floor(p);
            out = p < 0.5f ? p * 2.0f : (1.0f - p) * 2.0f;
            out = out * (1.0f + a) - a * 0.5f;
            out = clamp(out, 0.0f, 1.0f);
            break;
        }
        case OscDistortionType::kPhaseDistortionOdd: {
            float p = pd;
            if (p < 0.5f) out = std::pow(2.0f * p, 2.0f + a * 8.0f) * 0.5f;
            else out = 1.0f - std::pow(2.0f * (1.0f - p), 2.0f + a * 8.0f) * 0.5f;
            break;
        }
        case OscDistortionType::kPhaseDistortionOddFold: {
            float p = pd * (1.0f + a * 4.0f);
            p -= std::floor(p);
            out = (p < 0.5f) ? p * 2.0f : (1.0f - p) * 2.0f;
            out = std::pow(out, 2.0f);
            break;
        }
        default:
            out = phase;
            break;
    }

    return clamp(out, 0.0f, 1.0f);
}

} // namespace wave_frame_utils

} // namespace spectral