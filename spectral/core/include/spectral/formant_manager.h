#pragma once

#include "spectral/digital_svf.h"
#include "spectral/synth_constants.h"

namespace spectral {

class FormantManager {
public:
    static constexpr float kMinResonance = 4.0f;
    static constexpr float kMaxResonance = 30.0f;

    FormantManager(int num_formants = kNumFormants);
    ~FormantManager();

    void init(float sample_rate);
    void reset();
    void hardReset();

    DigitalSvf* getFormant(int index = 0) { return formants_[index]; }
    int numFormants() const { return num_formants_; }

    void process(const poly_float* input, poly_float* output, int num_frames);

private:
    int num_formants_;
    DigitalSvf** formants_;
    poly_float* temp_buffer_;
};

} // namespace spectral