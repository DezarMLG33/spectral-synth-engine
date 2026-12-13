#include "spectral/formant_manager.h"
#include "spectral/poly_values.h"
#include <cstring>

namespace spectral {

FormantManager::FormantManager(int num_formants) : num_formants_(num_formants) {
    formants_ = new DigitalSvf*[num_formants_];
    for (int i = 0; i < num_formants_; ++i) {
        formants_[i] = new DigitalSvf();
        formants_[i]->setResonanceBounds(kMinResonance, kMaxResonance);
    }
    temp_buffer_ = nullptr;
}

FormantManager::~FormantManager() {
    for (int i = 0; i < num_formants_; ++i) {
        delete formants_[i];
    }
    delete[] formants_;
    delete[] temp_buffer_;
}

void FormantManager::init(float sample_rate) {
    for (int i = 0; i < num_formants_; ++i) {
        formants_[i]->setSampleRate(sample_rate);
    }
    if (temp_buffer_) delete[] temp_buffer_;
    temp_buffer_ = new poly_float[kMaxBufferSize];
}

void FormantManager::reset() {
    for (int i = 0; i < num_formants_; ++i) {
        formants_[i]->hardReset();
    }
}

void FormantManager::hardReset() {
    reset();
}

void FormantManager::process(const poly_float* input, poly_float* output, int num_frames) {
    // Clear output
    for (int f = 0; f < num_frames; ++f) {
        output[f] = poly_zero();
    }

    // Sum all formant outputs
    for (int i = 0; i < num_formants_; ++i) {
        formants_[i]->processWithInput(input, temp_buffer_, num_frames);
        for (int f = 0; f < num_frames; ++f) {
            output[f] = poly_add(output[f], temp_buffer_[f]);
        }
    }
}

} // namespace spectral