#include "spectral/preset_loader.h"
#include "spectral/sound_engine.h"
#include "spectral/parameter_registry.h"
#include "spectral/wavetable.h"
#include "spectral/sample_source.h"
#include "spectral/common.h"
#include <fstream>
#include <vector>
#include <algorithm>

namespace spectral {

PresetLoader::PresetLoader(SoundEngine* engine) : engine_(engine) {
    param_registry_ = &engine->getParameters();
}

bool PresetLoader::loadFromFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return false;

    std::string json_str((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return loadFromJSON(json_str);
}

bool PresetLoader::loadFromJSON(const std::string& json_str) {
    try {
        nlohmann::json data = nlohmann::json::parse(json_str);

        std::string version = data.value("synth_version", "1.0.0");
        migratePreset(data, version);

        if (data.find("settings") != data.end()) applySettings(data["settings"]);
        if (data.find("modulations") != data.end()) applyModulations(data["modulations"]);
        if (data.find("wavetables") != data.end()) applyWavetables(data["wavetables"]);
        if (data.find("lfos") != data.end()) applyLFOs(data["lfos"]);
        if (data.find("sample") != data.end()) applySample(data["sample"]);

        return true;
    } catch (...) {
        return false;
    }
}

void PresetLoader::migratePreset(nlohmann::json& /*data*/, const std::string& /*version*/) {
    // Simplified - full implementation would handle version migrations
}

void PresetLoader::applySettings(const nlohmann::json& settings) {
    for (auto it = settings.begin(); it != settings.end(); ++it) {
        const std::string& name = it.key();
        float value = it.value().get<float>();
        engine_->setParameter(name, value);
    }
}

void PresetLoader::applyModulations(const nlohmann::json& modulations) {
    int idx = 0;
    for (const auto& mod : modulations) {
        if (idx >= 64) break;
        ModulationConnection conn;
        conn.source_name = mod.value("source", "");
        conn.dest_name = mod.value("destination", "");
        conn.amount = mod.value("amount", 0.0f);
        conn.power = mod.value("power", 0.0f);
        conn.bipolar = mod.value("bipolar", false);
        conn.stereo = mod.value("stereo", false);
        conn.bypass = mod.value("bypass", false);

        engine_->getModulationProcessor()->setConnection(idx, conn);
        idx++;
    }
}

void PresetLoader::applyWavetables(const nlohmann::json& wavetables) {
    int idx = 0;
    for (const auto& wt_data : wavetables) {
        if (idx >= 3) break;
        Wavetable* wt = engine_->getWavetable(idx);
        WavetableCreator creator;
        creator.name = wt_data.value("name", "");
        creator.process(wt);
        idx++;
    }
}

void PresetLoader::applyLFOs(const nlohmann::json& lfos) {
    int idx = 0;
    for (const auto& lfo_data : lfos) {
        if (idx >= 8) break;
        // LFO parameter application
        idx++;
    }
}

void PresetLoader::applySample(const nlohmann::json& sample_data) {
    SampleSource* sample = engine_->getSample();
    if (sample_data.find("data") != sample_data.end()) {
        std::string b64 = sample_data["data"];
        std::vector<float> pcm = decodeBase64PCM16(b64);
        int channels = sample_data.value("channels", 1);
        float sr = sample_data.value("sample_rate", 44100.0f);
        sample->loadSample(pcm.data(), pcm.size() / channels, channels, sr);
    }
}

std::vector<float> PresetLoader::decodeBase64PCM16(const std::string& b64) {
    static const char* alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::vector<uint8_t> bytes;
    bytes.reserve(b64.size() * 3 / 4);

    for (size_t i = 0; i < b64.size(); i += 4) {
        uint32_t sextet[4] = {0,0,0,0};
        for (int j = 0; j < 4 && i+j < b64.size(); ++j) {
            const char* pos = strchr(alphabet, b64[i+j]);
            if (pos) sextet[j] = pos - alphabet;
        }
        bytes.push_back((sextet[0] << 2) | (sextet[1] >> 4));
        if (i+2 < b64.size() && b64[i+2] != '=') bytes.push_back(((sextet[1] & 0xF) << 4) | (sextet[2] >> 2));
        if (i+3 < b64.size() && b64[i+3] != '=') bytes.push_back(((sextet[2] & 0x3) << 6) | sextet[3]);
    }

    std::vector<float> out;
    out.reserve(bytes.size() / 2);
    for (size_t i = 0; i + 1 < bytes.size(); i += 2) {
        int16_t s = static_cast<int16_t>(bytes[i] | (bytes[i+1] << 8));
        out.push_back(s / 32768.0f);
    }
    return out;
}

} // namespace spectral