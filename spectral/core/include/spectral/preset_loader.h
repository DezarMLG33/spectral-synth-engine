#pragma once

#include "spectral/sound_engine.h"
#include "spectral/parameter_registry.h"
#include <string>
#include "json.h"

namespace spectral {

class PresetLoader {
public:
    PresetLoader(SoundEngine* engine);

    bool loadFromFile(const std::string& path);
    bool loadFromJSON(const std::string& json_str);

private:
    SoundEngine* engine_ = nullptr;
    ParameterRegistry* param_registry_ = nullptr;

    void migratePreset(nlohmann::json& data, const std::string& version);

    void applySettings(const nlohmann::json& settings);
    void applyModulations(const nlohmann::json& modulations);
    void applyWavetables(const nlohmann::json& wavetables);
    void applyLFOs(const nlohmann::json& lfos);
    void applySample(const nlohmann::json& sample);

    std::vector<float> decodeBase64PCM16(const std::string& b64);
};

} // namespace spectral