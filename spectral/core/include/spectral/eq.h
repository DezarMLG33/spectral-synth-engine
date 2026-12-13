#pragma once

#include "spectral/processor.h"
#include "spectral/digital_svf.h"
#include "spectral/futils.h"
#include "spectral/poly_values.h"

namespace spectral {

class Eq : public Processor {
public:
    static constexpr int kNumInputs = 18;
    static constexpr int kNumOutputs = 1;

    enum {
        kAudio,
        kLowMode,       // 0 = highpass, 1 = lowshelf
        kBandMode,      // 0 = notch, 1 = bandpass
        kHighMode,      // 0 = lowpass, 1 = highshelf
        kLowCutoff,
        kLowResonance,
        kLowGain,
        kBandCutoff,
        kBandResonance,
        kBandGain,
        kHighCutoff,
        kHighResonance,
        kHighGain,
        kLowFreq,       // alias for cutoff, for modulation
        kMidFreq,
        kHighFreq,
        kNumInputsAlt
    };

    enum {
        kAudioOutput,
        kNumOutputs
    };

    Eq() : Processor(kNumInputs, kNumOutputs),
           low_mode_(0), band_mode_(0), high_mode_(0),
           sample_rate_(44100.0f) {
        // Initialize all 6 DigitalSvf instances
        for (int i = 0; i < 6; ++i) {
            svf_[i] = DigitalSvf();
            svf_[i].setSampleRate(sample_rate_);
        }

        // Set default styles
        svf_[0].setBasic(true);  // low
        svf_[1].setBasic(true);  // band
        svf_[2].setBasic(true);  // high
        svf_[3].setBasic(true);  // low2
        svf_[4].setBasic(true);  // low3
        svf_[5].setBasic(true);  // high2

        // Initialize coefficients
        low_cutoff_ = poly_splat(60.0f);    // C4
        low_resonance_ = poly_splat(0.5f);
        low_gain_ = poly_splat(0.0f);

        band_cutoff_ = poly_splat(60.0f);
        band_resonance_ = poly_splat(0.5f);
        band_gain_ = poly_splat(0.0f);

        high_cutoff_ = poly_splat(60.0f);
        high_resonance_ = poly_splat(0.5f);
        high_gain_ = poly_splat(0.0f);

        low_mode_ = 0;  // 0 = highpass
        band_mode_ = 0; // 0 = notch
        high_mode_ = 0; // 0 = lowpass
    }

    virtual ~Eq() = default;

    void setSampleRate(float sr) override {
        Processor::setSampleRate(sr);
        sample_rate_ = sr;
        for (int i = 0; i < 6; ++i) {
            svf_[i].setSampleRate(sr);
        }
    }

    void process(int num_frames) override {
        if (!input(kAudio).source) return;
        processWithInput(input(kAudio).source->data(), num_frames);
    }

    void processWithInput(const poly_float* audio_in, int num_frames) {
        poly_float* audio_out = output(kAudioOutput).data();

        // --- Low band ---
        // Mode: 0 = highpass, 1 = lowshelf
        poly_float low_c = input(kLowCutoff).source ? input(kLowCutoff).source->data()[0][0] : low_cutoff_.data()[0];
        poly_float low_r = input(kLowResonance).source ? input(kLowResonance).source->data()[0][0] : low_resonance_.data()[0];
        poly_float low_g = input(kLowGain).source ? input(kLowGain).source->data()[0] : low_gain_.data()[0];

        int low_mode = input(kLowMode).source ? static_cast<int>(input(kLowMode).source->data()[0][0]) : low_mode_;
        // Clamp mode to 0 or 1
        low_mode = futils::clamp(low_mode, 0, 1);

        svf_[0].setupFilter12(low_c, low_r, low_g, low_mode);  // k12Db lowpass or shelving

        // --- Band ---
        // Mode: 0 = notch, 1 = bandpass
        poly_float band_c = input(kBandCutoff).source ? input(kBandCutoff).source->data()[0][0] : band_cutoff_.data()[0];
        poly_float band_r = input(kBandResonance).source ? input(kBandResonance).source->data()[0][0] : band_resonance_.data()[0];
        poly_float band_g = input(kBandGain).source ? input(kBandGain).source->data()[0] : band_gain_.data()[0];

        int band_mode = input(kBandMode).source ? static_cast<int>(input(kBandMode).source->data()[0][0]) : band_mode_;
        band_mode = futils::clamp(band_mode, 0, 1);

        svf_[1].setupFilter12(band_c, band_r, band_g, band_mode);

        // --- High band ---
        // Mode: 0 = lowpass, 1 = highshelf
        poly_float high_c = input(kHighCutoff).source ? input(kHighCutoff).source->data()[0][0] : high_cutoff_.data()[0];
        poly_float high_r = input(kHighResonance).source ? input(kHighResonance).source->data()[0][0] : high_resonance_.data()[0];
        poly_float high_g = input(kHighGain).source ? input(kHighGain).source->data()[0] : high_gain_.data()[0];

        int high_mode = input(kHighMode).source ? static_cast<int>(input(kHighMode).source->data()[0][0]) : high_mode_;
        high_mode = futils::clamp(high_mode, 0, 1);

        svf_[2].setupFilter12(high_c, high_r, high_g, high_mode);

        // Chain: low -> band -> high
        // Process low band first
        poly_float low_out[1];
        svf_[0].processWithInput(audio_in, num_frames, low_out);

        // Process band with low output
        poly_float band_out[1];
        svf_[1].processWithInput(low_out, num_frames, band_out);

        // Process high band with band output
        poly_float high_out[1];
        svf_[2].processWithInput(band_out, num_frames, high_out);

        // Equal-power crossfade based on mode settings
        // When all modes are "active" (shelves), mix differently
        poly_float mix = poly_splat(0.5f);  // default 50/50
        if (input(kLowMode).source) {
            poly_float lm = input(kLowMode).source->data()[0][0];
            mix = poly_mul(poly_splat(1.0f - lm), poly_splat(0.5f));
        }
        audio_out[0] = futils::interpolate(audio_in[0], high_out[0], mix);

        // Update stored mode values for next block
        low_mode_ = low_mode;
        band_mode_ = band_mode;
        high_mode_ = high_mode;
    }

    void correctToTime(double seconds) override {
        // Not applicable for EQ effect, but required by Processor interface
        (void)seconds;
    }

private:
    DigitalSvf svf_[6];  // 6 SVF stages for 3-band EQ

    int low_mode_;
    int band_mode_;
    int high_mode_;

    poly_float sample_rate_;

    // Parameter defaults
    OutputBuffer low_cutoff_;
    OutputBuffer low_resonance_;
    OutputBuffer low_gain_;
    OutputBuffer band_cutoff_;
    OutputBuffer band_resonance_;
    OutputBuffer band_gain_;
    OutputBuffer high_cutoff_;
    OutputBuffer high_resonance_;
    OutputBuffer high_gain_;
};

} // namespace spectral