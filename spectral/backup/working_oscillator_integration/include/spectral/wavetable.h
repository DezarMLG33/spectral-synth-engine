#pragma once

#include "spectral/wave_frame.h"
#include "spectral/synth_constants.h"
#include "spectral/poly_values.h"
#include <vector>
#include <string>

namespace spectral {

class Wavetable {
public:
    Wavetable();
    ~Wavetable() = default;

    void setNumFrames(int n) {
        num_frames = clamp(n, 1, kNumOscillatorWaveFrames);
        frames.resize(num_frames);
    }

    int getNumFrames() const { return num_frames; }
    WaveFrame& getFrame(int idx) { return frames[clamp(idx, 0, num_frames - 1)]; }
    const WaveFrame& getFrame(int idx) const { return frames[clamp(idx, 0, num_frames - 1)]; }

    void loadPredefinedWaveform(PredefinedWaveFrames::Waveform wf);
    void loadWaveFrame(const WaveFrame* src, int frame_idx);
    void loadDefaultWavetable();

    void postProcess(float base_frequency = 440.0f);

    const float* getFrequencyAmplitudes(float midi_note) const;
    const float* getFrequencyAmplitudes(int frame_idx, int mip_level) const;

    float lookup(float phase, int frame_index) const;
    int getMipLevel(float freq_hz, float sample_rate) const;

    void startFrameFade(int from_frame, int to_frame, float duration_sec, float sample_rate);
    void processFrameFade(int num_frames);
    bool isFading() const { return fade_active; }

private:
    static constexpr int kMaxMipLevels = 11;

    struct MipMappedFrame {
        std::vector<float> amplitudes;
    };

    std::vector<WaveFrame> frames;
    std::vector<MipMappedFrame> mip_frames;
    int num_frames = 1;

    bool fade_active = false;
    int fade_from = 0, fade_to = 0;
    int fade_frames_remaining = 0;
    float fade_inc = 0.0f;
    float fade_pos = 0.0f;
    std::vector<float> fade_buffer;

    void computeMipmaps(int frame_idx);
};

class WavetableCreator {
public:
    enum ModifierType {
        kWaveSource, kPhase, kSpectral, kSlew, kWavefolder
    };

    struct Modifier {
        ModifierType type;
        std::vector<float> params;
    };

    std::string name;
    std::vector<WaveFrame> frames;
    std::vector<Modifier> modifiers;

    float pitch[4] = {0, 0, 0, 0};
    float unison_detune = 0.5f;
    int   unison_voices = 1;
    float stereo_spread = 1.0f;

    void process(Wavetable* target) const;
};

} // namespace spectral