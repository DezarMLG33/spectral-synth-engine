#include "spectral/wavetable.h"
#include "spectral/wave_frame.h"
#include "spectral/common.h"
#include "spectral/synth_constants.h"
#include <cmath>
#include <algorithm>

namespace spectral {

Wavetable::Wavetable() {
    frames.resize(kNumOscillatorWaveFrames);
    mip_frames.resize(kNumOscillatorWaveFrames);
    num_frames = 1;
    fade_buffer.resize(kWaveformSize);
}

void Wavetable::loadPredefinedWaveform(PredefinedWaveFrames::Waveform wf) {
    const WaveFrame* src = PredefinedWaveFrames::getWaveFrame(wf);
    frames[0] = *src;
    num_frames = 1;
}

void Wavetable::loadWaveFrame(const WaveFrame* src, int frame_idx) {
    int idx = clamp(frame_idx, 0, kNumOscillatorWaveFrames - 1);
    frames[idx] = *src;
    if (idx >= num_frames) num_frames = idx + 1;
}

void Wavetable::loadDefaultWavetable() {
    loadPredefinedWaveform(PredefinedWaveFrames::kSaw);
}

void Wavetable::computeMipmaps(int frame_idx) {
    VITAL_ASSERT(frame_idx >= 0 && frame_idx < num_frames);

    MipMappedFrame& mip = mip_frames[frame_idx];
    mip.amplitudes.assign(kNumHarmonics * kMaxMipLevels, 0.0f);

    const float* src = frames[frame_idx].frequency_amplitudes.data();
    float* dst = mip.amplitudes.data();
    std::copy(src, src + kNumHarmonics, dst);

    for (int level = 1; level < kMaxMipLevels; ++level) {
        float* prev = mip.amplitudes.data() + (level - 1) * kNumHarmonics;
        float* curr = mip.amplitudes.data() + level * kNumHarmonics;

        int prev_harmonics = kNumHarmonics >> (level - 1);
        int curr_harmonics = kNumHarmonics >> level;

        for (int i = 0; i < curr_harmonics; ++i) {
            curr[i] = (prev[2*i] + prev[2*i + 1]) * 0.5f;
        }
        for (int i = curr_harmonics; i < kNumHarmonics; ++i) {
            curr[i] = 0.0f;
        }
    }
}

void Wavetable::postProcess(float base_frequency) {
    (void)base_frequency;
    for (int i = 0; i < num_frames; ++i) {
        frames[i].computeFrequencyAmplitudes();
        computeMipmaps(i);
    }
}

const float* Wavetable::getFrequencyAmplitudes(float midi_note) const {
    if (num_frames == 0) return nullptr;

    float freq = 440.0f * std::pow(2.0f, (midi_note - 69.0f) / 12.0f);
    float sample_rate = 44100.0f;
    int level = 0;
    while (level < kMaxMipLevels - 1 && freq > sample_rate / (4.0f * (1 << level))) {
        level++;
    }
    level = clamp(level, 0, kMaxMipLevels - 1);

    return mip_frames[0].amplitudes.data() + level * kNumHarmonics;
}

const float* Wavetable::getFrequencyAmplitudes(int frame_idx, int mip_level) const {
    if (frame_idx < 0 || frame_idx >= num_frames) return nullptr;
    mip_level = clamp(mip_level, 0, kMaxMipLevels - 1);
    return mip_frames[frame_idx].amplitudes.data() + mip_level * kNumHarmonics;
}

float Wavetable::lookup(float phase, int frame_index) const {
    frame_index = clamp(frame_index, 0, num_frames - 1);
    const auto& frame = frames[frame_index];

    phase = wrapPhase(phase);
    float idx = phase * (kWaveformSize - 1);
    int i0 = static_cast<int>(idx);
    int i1 = (i0 + 1) % kWaveformSize;
    float t = idx - i0;

    return frame.samples[i0] * (1.0f - t) + frame.samples[i1] * t;
}

int Wavetable::getMipLevel(float freq_hz, float sample_rate) const {
    int level = 0;
    while (level < kMaxMipLevels - 1 && freq_hz > sample_rate / (4.0f * (1 << level))) {
        level++;
    }
    return clamp(level, 0, kMaxMipLevels - 1);
}

void Wavetable::startFrameFade(int from_frame, int to_frame,
                               float duration_sec, float sample_rate) {
    from_frame = clamp(from_frame, 0, num_frames - 1);
    to_frame = clamp(to_frame, 0, num_frames - 1);

    if (from_frame == to_frame) {
        fade_active = false;
        return;
    }

    fade_active = true;
    fade_from = from_frame;
    fade_to = to_frame;
    fade_frames_remaining = static_cast<int>(duration_sec * sample_rate);
    fade_inc = 1.0f / std::max(1, fade_frames_remaining);
    fade_pos = 0.0f;
}

void Wavetable::processFrameFade(int num_frames) {
    if (!fade_active) return;

    const auto& frame_a = frames[fade_from];
    const auto& frame_b = frames[fade_to];

    int frames_to_process = std::min(num_frames, fade_frames_remaining);
    for (int i = 0; i < frames_to_process; ++i) {
        float t = fade_pos;
        for (int s = 0; s < kWaveformSize; ++s) {
            fade_buffer[s] = frame_a.samples[s] * (1.0f - t) + frame_b.samples[s] * t;
        }
        fade_pos += fade_inc;
        fade_frames_remaining--;
    }

    if (fade_frames_remaining <= 0) {
        fade_active = false;
        frames[fade_from] = frames[fade_to];
    }
}

void WavetableCreator::process(Wavetable* target) const {
    if (!target) return;

    target->setNumFrames(static_cast<int>(frames.size()));
    for (size_t i = 0; i < frames.size() && i < kNumOscillatorWaveFrames; ++i) {
        target->loadWaveFrame(&frames[i], static_cast<int>(i));
    }
    target->postProcess();
}

} // namespace spectral