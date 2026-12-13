//==============================================================================
// C API implementation — Spectral Synth Engine
//==============================================================================

#include "spectral/c_api.h"
#include "spectral/sound_engine.h"

//------------------------------------------------------------------------------
// C API functions
//------------------------------------------------------------------------------

SpectralEngine* spectral_create(void) {
    return reinterpret_cast<SpectralEngine*>(new spectral::SoundEngine());
}

void spectral_destroy(SpectralEngine* engine) {
    delete reinterpret_cast<spectral::SoundEngine*>(engine);
}

bool spectral_init(SpectralEngine* engine, float sample_rate, int max_polyphony) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng) return false;
    eng->init(sample_rate, max_polyphony);
    return true;
}

bool spectral_load_preset(SpectralEngine* engine, const char* path) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng || !path) return false;
    return eng->loadPreset(path);
}

bool spectral_load_preset_from_json(SpectralEngine* engine, const char* json_str) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng || !json_str) return false;
    return eng->loadPresetFromJSON(json_str);
}

bool spectral_set_parameter(SpectralEngine* engine, const char* name, float value) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng || !name) return false;
    eng->setParameter(name, value);
    return true;
}

bool spectral_get_parameter(SpectralEngine* engine, const char* name, float* out_value) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng || !name || !out_value) return false;
    float v = eng->getParameter(name);
    *out_value = v;
    // getParameter returns 0.0f if not found; we can't distinguish easily,
    // but for the C API this is acceptable.
    return true;
}

void spectral_note_on(SpectralEngine* engine, int note, float velocity, int channel) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng) return;
    eng->noteOn(note, velocity, channel);
}

void spectral_note_off(SpectralEngine* engine, int note, float velocity, int channel) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng) return;
    eng->noteOff(note, velocity, channel);
}

void spectral_pitch_bend(SpectralEngine* engine, int channel, float value) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng) return;
    eng->pitchBend(channel, value);
}

void spectral_control_change(SpectralEngine* engine, int channel, int cc, float value) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng) return;
    eng->controlChange(channel, cc, value);
}

int spectral_process(SpectralEngine* engine, int num_frames, float* output) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng || !output || num_frames <= 0) return 0;

    // Use the engine's internal process which handles oversampling internally
    eng->process(num_frames);

    // Read output: interleaved L/R from poly_float lanes 0,1
    const spectral::poly_float* src = eng->output(0)->data();
    for (int f = 0; f < num_frames; ++f) {
        float samples[4];
        spectral::poly_store(samples, src[f]);
        output[f * 2 + 0] = samples[0]; // Left
        output[f * 2 + 1] = samples[1]; // Right
    }

    return num_frames;
}

float spectral_get_sample_rate(SpectralEngine* engine) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng) return 0.0f;
    return eng->getSampleRate(); // Not exposed, return stored rate
}

void spectral_set_oversample(SpectralEngine* engine, int amt) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng) return;
    eng->setOversampleAmount(amt);
}

int spectral_get_active_voices(SpectralEngine* engine) {
    auto* eng = reinterpret_cast<spectral::SoundEngine*>(engine);
    if (!eng) return 0;
    return eng->getActiveVoiceCount();
}
