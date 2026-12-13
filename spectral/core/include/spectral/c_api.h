#pragma once

//==============================================================================
// C API — Spectral Synth Engine
//
// Una interfaz C estable para integrar el motor DSP desde otros lenguajes
// (C, C++, Python, etc.). Todas las funciones son extern "C" y no lanzan
// excepciones. Los errores se comunican mediante valores de retorno bool/int.
//==============================================================================

#include <cstdint>
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif

// Opaque handle to a SoundEngine instance
typedef struct SpectralEngine SpectralEngine;

// Create / destroy engine
SpectralEngine* spectral_create(void);
void          spectral_destroy(SpectralEngine* engine);

// Initialize engine with sample rate and max polyphony
// Returns true on success
bool spectral_init(SpectralEngine* engine, float sample_rate, int max_polyphony);

// Load a .vital preset file
// Returns true on success
bool spectral_load_preset(SpectralEngine* engine, const char* path);

// Load a preset from a JSON string in memory
// Returns true on success
bool spectral_load_preset_from_json(SpectralEngine* engine, const char* json_str);

// Set a parameter by name (e.g. "osc_1_volume", "filter_1_cutoff")
// Returns true if the parameter exists
bool spectral_set_parameter(SpectralEngine* engine, const char* name, float value);

// Get a parameter by name
// Returns true if the parameter exists, writes value to out_value
bool spectral_get_parameter(SpectralEngine* engine, const char* name, float* out_value);

// MIDI events
void spectral_note_on(SpectralEngine* engine, int note, float velocity, int channel);
void spectral_note_off(SpectralEngine* engine, int note, float velocity, int channel);
void spectral_pitch_bend(SpectralEngine* engine, int channel, float value);
void spectral_control_change(SpectralEngine* engine, int channel, int cc, float value);

// Process audio
// num_frames: number of stereo frames to render
// output: interleaved L/R float buffer of size num_frames * 2
// Returns the number of frames actually processed
int spectral_process(SpectralEngine* engine, int num_frames, float* output);

// Get current sample rate
float spectral_get_sample_rate(SpectralEngine* engine);

// Set oversampling amount (1, 2, 4, 8)
void spectral_set_oversample(SpectralEngine* engine, int amt);

// Get active voice count
int spectral_get_active_voices(SpectralEngine* engine);

#ifdef __cplusplus
} // extern "C"

//------------------------------------------------------------------------------
// C++ RAII wrapper
//------------------------------------------------------------------------------
#include <string>
#include <unordered_map>

namespace spectral {

class Engine {
public:
    Engine() { handle_ = spectral_create(); }
    ~Engine() { if (handle_) spectral_destroy(handle_); }

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
    Engine(Engine&& other) noexcept : handle_(other.handle_) { other.handle_ = nullptr; }
    Engine& operator=(Engine&& other) noexcept {
        if (this != &other) { if (handle_) spectral_destroy(handle_); handle_ = other.handle_; other.handle_ = nullptr; }
        return *this;
    }

    operator SpectralEngine*() { return handle_; }
    SpectralEngine* get() { return handle_; }

    bool init(float sample_rate = 44100.0f, int max_polyphony = 32) {
        return spectral_init(handle_, sample_rate, max_polyphony);
    }

    bool loadPreset(const std::string& path) {
        return spectral_load_preset(handle_, path.c_str());
    }

    bool loadPresetFromJSON(const std::string& json_str) {
        return spectral_load_preset_from_json(handle_, json_str.c_str());
    }

    bool setParameter(const std::string& name, float value) {
        return spectral_set_parameter(handle_, name.c_str(), value);
    }

    bool getParameter(const std::string& name, float* out_value) {
        return spectral_get_parameter(handle_, name.c_str(), out_value);
    }

    void noteOn(int note, float velocity, int channel = 0) {
        spectral_note_on(handle_, note, velocity, channel);
    }

    void noteOff(int note, float velocity, int channel = 0) {
        spectral_note_off(handle_, note, velocity, channel);
    }

    void pitchBend(int channel, float value) {
        spectral_pitch_bend(handle_, channel, value);
    }

    void controlChange(int channel, int cc, float value) {
        spectral_control_change(handle_, channel, cc, value);
    }

    int process(int num_frames, float* output) {
        return spectral_process(handle_, num_frames, output);
    }

    float getSampleRate() { return spectral_get_sample_rate(handle_); }
    void setOversample(int amt) { spectral_set_oversample(handle_, amt); }
    int getActiveVoices() { return spectral_get_active_voices(handle_); }

private:
    SpectralEngine* handle_ = nullptr;
};

} // namespace spectral
#endif
