//==============================================================================
// spectral_bindings.cpp — Emscripten bindings for Spectral Synth Engine
//
// Exposes the SoundEngine to JavaScript via WebAssembly.
// Requires Emscripten SDK to compile.
//==============================================================================

#include <emscripten/bind.h>
#include "spectral/sound_engine.h"

using namespace emscripten;

// Global engine instance (single instance for the WASM module)
static spectral::SoundEngine* g_engine = nullptr;

EMSCRIPTEN_BINDINGS(spectral_synth) {
    // Engine lifecycle
    function("init_spectral", []() {
        if (g_engine) delete g_engine;
        g_engine = new spectral::SoundEngine();
        g_engine->init(44100.0f, 32);
    });

    function("render_spectral", [](int numFrames) -> std::vector<float> {
        if (!g_engine) return {};
        g_engine->process(numFrames);
        const spectral::poly_float* src = g_engine->output(0)->data();
        std::vector<float> output(numFrames * 2);
        for (int i = 0; i < numFrames; ++i) {
            float samples[4];
            spectral::poly_store(samples, src[i]);
            output[i * 2 + 0] = samples[0];
            output[i * 2 + 1] = samples[1];
        }
        return output;
    });

    function("note_on", [](int note, float velocity) {
        if (g_engine) g_engine->noteOn(note, velocity);
    });

    function("note_off", [](int note, float velocity) {
        if (g_engine) g_engine->noteOff(note, velocity);
    });

    function("set_parameter", [](std::string name, float value) {
        if (g_engine) g_engine->setParameter(name, value);
    });

    function("get_parameter", [](std::string name) -> float {
        if (g_engine) return g_engine->getParameter(name);
        return 0.0f;
    });

    function("load_preset", [](std::string path) -> bool {
        if (g_engine) return g_engine->loadPreset(path);
        return false;
    });

    function("set_oversample", [](int amt) {
        if (g_engine) g_engine->setOversampleAmount(amt);
    });

    function("get_active_voices", []() -> int {
        if (g_engine) return g_engine->getActiveVoiceCount();
        return 0;
    });
}
