#pragma once

#include "spectral/processor.h"
#include "spectral/futils.h"
#include "spectral/poly_values.h"
#include <climits>

namespace spectral {

class Distortion : public Processor {
public:
    static constexpr float kMaxDrive = 30.0f;
    static constexpr float kMinDrive = -30.0f;
    static constexpr float kPeriodScale = 1.0f / 88200.0f;
    static constexpr float kMinDistortionMult = 32.0f / INT_MAX;

    enum {
        kAudio,
        kType,
        kDrive,
        kNumInputs
    };

    enum {
        kAudioOut,
        kDriveOut,
        kNumOutputs
    };

    enum Type {
        kSoftClip,
        kHardClip,
        kLinearFold,
        kSinFold,
        kBitCrush,
        kDownSample,
        kNumTypes
    };

    static FORCE_INLINE poly_float driveDbScale(poly_float db) {
        return futils::dbToMagnitude(futils::clamp(db, kMinDrive, kMaxDrive));
    }

    static FORCE_INLINE poly_float bitCrushScale(poly_float db) {
        constexpr float kDriveScale = 1.0f / (kMaxDrive - kMinDrive);

        poly_float drive = futils::max(db - kMinDrive, 0.0f) * kDriveScale;
        return futils::clamp(drive * drive, kMinDistortionMult, 1.0f);
    }

    static FORCE_INLINE poly_float downSampleScale(poly_float db) {
        constexpr float kDriveScale = 1.0f / (kMaxDrive - kMinDrive);

        poly_float drive = futils::max(db - kMinDrive, 0.0f) * kDriveScale;
        drive = -drive + 1.0f;
        drive = poly_splat(1.0f) / futils::clamp(drive * drive, kMinDistortionMult, 1.0f);
        return futils::max(drive * 0.99f, 1.0f) * kPeriodScale;
    }

    static poly_float getDriveValue(int type, poly_float input_drive);
    static poly_float getDrivenValue(int type, poly_float value, poly_float drive);

    Distortion();
    virtual ~Distortion() {}

    virtual void setSampleRate(float sr) override {
        Processor::setSampleRate(sr);
        sample_rate_ = sr;
    }

    virtual void setOversampleAmount(int amt) override {
        Processor::setOversampleAmount(amt);
    }

    virtual int numInputs() const override { return kNumInputs; }
    virtual int numOutputs() const override { return kNumOutputs; }
    virtual Input& input(int idx) override { return inputs[idx]; }
    virtual Output& output(int idx) override { return outputs[idx]; }

    virtual void process(int num_samples) override;

private:
    template <poly_float(*distort)(poly_float, poly_float), poly_float(*scale)(poly_float)>
    void processTimeInvariant(int num_samples, const poly_float* audio_in, const poly_float* drive,
                              poly_float* audio_out);

    void processDownSample(int num_samples, const poly_float* audio_in, const poly_float* drive,
                           poly_float* audio_out);

    poly_float last_distorted_value_ = poly_zero();
    poly_float current_samples_ = poly_zero();
    int type_ = kNumTypes;
    float sample_rate_ = 44100.0f;

    Input inputs[kNumInputs];
    Output outputs[kNumOutputs];
};

} // namespace spectral