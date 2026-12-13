#pragma once

#include "spectral/common.h"
#include <atomic>

namespace spectral {

class Value {
public:
    Value(float initial = 0.0f) : target(initial), current(initial) {}

    void set(float v) { target = v; }
    void setTarget(float v) { target = v; }
    float get() const { return current; }
    float getTarget() const { return target; }

    void process(int /*num_frames*/) {
        if (std::abs(current - target) < 0.0001f) {
            current = target;
            return;
        }
        float rate = 0.001f;
        current += (target - current) * rate;
    }

    void reset() { current = target; }

private:
    float target = 0.0f;
    float current = 0.0f;
};

class SmoothValue {
public:
    SmoothValue(float initial = 0.0f, float smooth_time_ms = 10.0f)
        : target(initial), current(initial) {
        setSmoothTime(smooth_time_ms);
    }

    void set(float v) { target = v; }
    void setTarget(float v) { target = v; }
    float get() const { return current; }

    void setSmoothTime(float ms) {
        smooth_time = ms;
        if (ms <= 0.0f) coeff = 1.0f;
        else coeff = 1.0f - std::exp(-1.0f / (ms * 0.001f * 44100.0f));
    }

    void setSampleRate(float sr) {
        sample_rate = sr;
        setSmoothTime(smooth_time);
    }

    void process(int num_frames) {
        if (coeff >= 1.0f) { current = target; return; }
        for (int i = 0; i < num_frames; ++i) {
            current += (target - current) * coeff;
        }
    }

    void reset() { current = target; }

private:
    float target = 0.0f, current = 0.0f;
    float smooth_time = 10.0f, coeff = 1.0f, sample_rate = 44100.0f;
};

class ValueSwitch {
public:
    ValueSwitch() = default;

    void set(bool on) { target = on ? 1.0f : 0.0f; }
    float get() const { return current; }

    void process(int /*num_frames*/) {
        if (std::abs(current - target) < 0.0001f) { current = target; return; }
        current += (target - current) * 0.01f;
    }

    bool isOn() const { return current > 0.5f; }

private:
    float target = 0.0f, current = 0.0f;
};

} // namespace spectral