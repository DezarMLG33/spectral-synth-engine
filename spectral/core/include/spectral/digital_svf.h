#pragma once

#include "spectral/synth_filter.h"
#include "spectral/synth_constants.h"
#include "spectral/filter_state.h"
#include "spectral/lookup_table.h"
#include "spectral/futils.h"
#include <array>

namespace spectral {

class DigitalSvf {
public:
    DigitalSvf();
    ~DigitalSvf() = default;

    void setBasic(bool basic) { basic_ = basic; }
    void setDriveCompensation(bool drive_compensation) { drive_compensation_ = drive_compensation; }
    void setResonanceBounds(float min, float max) {
        min_resonance_ = min;
        max_resonance_ = max;
    }

    void setupFilter(const FilterState& filter_state);
    void processWithInput(const poly_float* audio_in, poly_float* audio_out, int num_samples);
    void hardReset();
    void setSampleRate(float sr) { sample_rate_ = sr; }

private:
    float sample_rate_ = 44100.0f;
    struct FilterValues {
        poly_float v0, v1, v2;

        void hardReset() {
            v0 = poly_zero(); v1 = poly_zero(); v2 = poly_zero();
        }

        FilterValues getDelta(const FilterValues& target, float increment) const {
            FilterValues result;
            result.v0 = poly_mul(poly_sub(target.v0, v0), poly_splat(increment));
            result.v1 = poly_mul(poly_sub(target.v1, v1), poly_splat(increment));
            result.v2 = poly_mul(poly_sub(target.v2, v2), poly_splat(increment));
            return result;
        }

        void increment(const FilterValues& delta) {
            v0 = poly_add(v0, delta.v0);
            v1 = poly_add(v1, delta.v1);
            v2 = poly_add(v2, delta.v2);
        }
    };

    // SVF coefficient lookup table
    using SvfCoefficientLookup = OneDimLookup<futils::computeSvfOnePoleFilterCoefficient, 2048>;
    static const SvfCoefficientLookup svf_coefficient_lookup_;

    // State
    poly_float midi_cutoff_;
    FilterValues blends1_;
    FilterValues blends2_;
    poly_float drive_, post_multiply_;
    poly_float low_amount_, band_amount_, high_amount_;
    poly_float ic1eq_pre_, ic2eq_pre_;
    poly_float ic1eq_, ic2eq_;
    poly_float resonance_;

    float min_resonance_ = 0.5f;
    float max_resonance_ = 16.0f;
    bool basic_ = false;
    bool drive_compensation_ = true;

    // Core filter operations
    FORCE_INLINE poly_float tick(poly_float audio_in, poly_float coefficient,
                                 poly_float resonance, poly_float drive, FilterValues& blends);
    FORCE_INLINE poly_float tickBasic(poly_float audio_in, poly_float coefficient,
                                      poly_float resonance, poly_float drive, FilterValues& blends);
    FORCE_INLINE poly_float tick24(poly_float audio_in, poly_float coefficient,
                                   poly_float resonance, poly_float drive, FilterValues& blends);
    FORCE_INLINE poly_float tickBasic24(poly_float audio_in, poly_float coefficient,
                                        poly_float resonance, poly_float drive, FilterValues& blends);
    FORCE_INLINE poly_float tickDual(poly_float audio_in, poly_float coefficient,
                                     poly_float resonance, poly_float drive,
                                     FilterValues& blends1, FilterValues& blends2);

    void process12(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                   poly_float current_resonance, poly_float current_drive,
                   poly_float current_post_multiply, FilterValues& blends);

    void processBasic12(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                        poly_float current_resonance, poly_float current_drive,
                        poly_float current_post_multiply, FilterValues& blends);

    void process24(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                   poly_float current_resonance, poly_float current_drive,
                   poly_float current_post_multiply, FilterValues& blends);

    void processBasic24(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                        poly_float current_resonance, poly_float current_drive,
                        poly_float current_post_multiply, FilterValues& blends);

    void processDual(const poly_float* audio_in, poly_float* audio_out, int num_samples,
                     poly_float current_resonance, poly_float current_drive,
                     poly_float current_post_multiply,
                     FilterValues& blends1, FilterValues& blends2);

    static constexpr float kMinCutoff = 1.0f;
    static constexpr float kMaxGain = 15.0f;
    static constexpr float kMinGain = -15.0f;
};

} // namespace spectral
