#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"
#include "spectral/synth_constants.h"

namespace spectral {

class Envelope {
public:
    enum Segment {
        kDelay = 0, kAttack = 1, kHold = 2, kDecay = 3,
        kSustain = 4, kRelease = 5, kNumSegments
    };

    Envelope();
    ~Envelope() = default;

    void setDelay(float sec) { delay = clamp(sec, 0.0f, 1.414f); }
    void setAttack(float sec) { attack = clamp(sec, 0.0f, 2.378f); }
    void setHold(float sec) { hold = clamp(sec, 0.0f, 1.414f); }
    void setDecay(float sec) { decay = clamp(sec, 0.0f, 2.378f); }
    void setRelease(float sec) { release = clamp(sec, 0.0f, 2.378f); }
    void setSustain(float level) { sustain = clamp(level, 0.0f, 1.0f); }

    void setAttackPower(float p) { attack_power = clamp(p, -20.0f, 20.0f); }
    void setDecayPower(float p) { decay_power = clamp(p, -20.0f, 20.0f); }
    void setReleasePower(float p) { release_power = clamp(p, -20.0f, 20.0f); }

    void setSampleRate(float sr) { sample_rate = sr; }

    void noteOn(float velocity = 1.0f);
    void noteOff();

    float process();
    void processAudio(poly_float* output, int num_frames);

    Segment getSegment() const { return segment; }
    float getValue() const { return value; }

    void reset();

private:
    float delay = 0.0f, attack = 0.15f, hold = 0.0f, decay = 1.0f, release = 0.55f;
    float sustain = 1.0f;

    float attack_power = 0.0f, decay_power = -2.0f, release_power = -2.0f;

    float sample_rate = 44100.0f;

    Segment segment = kDelay;
    float value = 0.0f;
    float target = 0.0f;
    float rate = 0.0f;
    float power = 1.0f;
    int samples_remaining = 0;

    float velocity = 1.0f;

    float timeToRate(float time_sec, float power_curve);
};

} // namespace spectral