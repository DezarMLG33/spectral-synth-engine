#include "spectral/preset_loader.h"
#include "spectral/sound_engine.h"
#include "spectral/parameter_registry.h"
#include "spectral/wavetable.h"
#include "spectral/sample_source.h"
#include "spectral/common.h"
#include "spectral/line_generator.h"
#include <fstream>
#include <vector>
#include <algorithm>
#include <cstring>
#include <cmath>

namespace spectral {

PresetLoader::PresetLoader(SoundEngine* engine) : engine_(engine) {
    param_registry_ = &engine->getParameters();
}

bool PresetLoader::loadFromFile(const std::string& path) {
    // Security H1: Reject path traversal attempts
    if (path.find("..") != std::string::npos) return false;
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return false;

    std::string json_str((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return loadFromJSON(json_str);
}

bool PresetLoader::loadFromJSON(const std::string& json_str) {
    // Security H3: Reject oversized JSON to prevent OOM / DoS
    if (json_str.size() > 10 * 1024 * 1024) return false;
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

void PresetLoader::migratePreset(nlohmann::json& data, const std::string& version) {
    // Handle version migrations from older preset formats to the current one.
    // Currently we support "1.0.0" as the base version. Future migrations
    // would be added here as new preset versions are introduced.
    if (version.empty() || version == "1.0.0") {
        // Already at current version, nothing to migrate.
        return;
    }

    // Example future migration:
    // if (version == "0.9.0") {
    //     // Rename old parameter keys to new ones
    //     if (data["settings"].contains("old_osc_vol")) {
    //         data["settings"]["osc_1_volume"] = data["settings"]["old_osc_vol"];
    //         data["settings"].erase("old_osc_vol");
    //     }
    //     data["synth_version"] = "1.0.0";
    // }
}

void PresetLoader::applySettings(const nlohmann::json& settings) {
    for (auto it = settings.begin(); it != settings.end(); ++it) {
        const std::string& name = it.key();
        float value = it.value().get<float>();
        // Security M1: Reject NaN / Inf parameter values
        if (!std::isfinite(value)) continue;
        engine_->setParameter(name, value);
    }
}

void PresetLoader::applyModulations(const nlohmann::json& modulations) {
    int idx = 0;
    for (const auto& mod : modulations) {
        if (idx >= kMaxModulationConnections) break;
        ModulationConnection conn;
        conn.source_name = mod.value("source", "");
        conn.dest_name = mod.value("destination", "");
        conn.amount = mod.value("amount", 0.0f);
        conn.power = mod.value("power", 0.0f);
        conn.bipolar = mod.value("bipolar", false);
        conn.stereo = mod.value("stereo", false);
        conn.bypass = mod.value("bypass", false);

        // Line mapping points (optional)
        if (mod.find("line_mapping") != mod.end() && mod["line_mapping"].is_array()) {
            std::vector<LinePoint> points;
            for (const auto& pt : mod["line_mapping"]) {
                LinePoint p;
                p.x = pt.value("x", 0.0f);
                p.y = pt.value("y", 0.0f);
                points.push_back(p);
            }
            conn.line_mapping.loadFromPoints(points);
        }

        engine_->getModulationProcessor()->setConnection(idx, conn);
        idx++;
    }
}

void PresetLoader::applyWavetables(const nlohmann::json& wavetables) {
    int idx = 0;
    for (const auto& wt_data : wavetables) {
        if (idx >= 3) break; // SoundEngine has 3 wavetables
        Wavetable* wt = engine_->getWavetable(idx);

        WavetableCreator creator;
        creator.name = wt_data.value("name", "Untitled");
        creator.unison_detune = wt_data.value("unison_detune", 0.5f);
        creator.unison_voices = wt_data.value("unison_voices", 1);
        creator.stereo_spread = wt_data.value("stereo_spread", 1.0f);

        // Read pitch array (4 values) if present
        if (wt_data.find("pitch") != wt_data.end() && wt_data["pitch"].is_array()) {
            for (int i = 0; i < 4 && i < wt_data["pitch"].size(); ++i) {
                creator.pitch[i] = wt_data["pitch"][i].get<float>();
            }
        }

        // Read frames if present
        if (wt_data.find("frames") != wt_data.end() && wt_data["frames"].is_array()) {
            int frame_idx = 0;
            for (const auto& frame_data : wt_data["frames"]) {
                if (frame_idx >= kNumOscillatorWaveFrames) break;

                WaveFrame frame;
                frame.phase = frame_data.value("phase", 0.0f);
                frame.gain = frame_data.value("gain", 1.0f);

                // Read samples array if present
                if (frame_data.find("samples") != frame_data.end() &&
                    frame_data["samples"].is_array()) {
                    int sample_count = 0;
                    for (const auto& s : frame_data["samples"]) {
                        if (sample_count >= kWaveformSize) break;
                        frame.samples[sample_count] = s.get<float>();
                        sample_count++;
                    }
                    // Zero-fill remaining samples
                    for (int s = sample_count; s < kWaveformSize; ++s) {
                        frame.samples[s] = 0.0f;
                    }
                }

                // Read frequency_amplitudes if present
                if (frame_data.find("frequency_amplitudes") != frame_data.end() &&
                    frame_data["frequency_amplitudes"].is_array()) {
                    int harm_count = 0;
                    for (const auto& h : frame_data["frequency_amplitudes"]) {
                        if (harm_count >= kNumHarmonics) break;
                        frame.frequency_amplitudes[harm_count] = h.get<float>();
                        harm_count++;
                    }
                    for (int h = harm_count; h < kNumHarmonics; ++h) {
                        frame.frequency_amplitudes[h] = 0.0f;
                    }
                }

                wt->loadWaveFrame(&frame, frame_idx);
                frame_idx++;
            }
            wt->setNumFrames(frame_idx > 0 ? frame_idx : 1);
        }

        creator.process(wt);
        wt->postProcess(440.0f);
        idx++;
    }
}

void PresetLoader::applyLFOs(const nlohmann::json& lfos) {
    int idx = 0;
    for (const auto& lfo_data : lfos) {
        if (idx >= kNumLfos) break;
        // LFO parameter application - read basic LFO settings
        // The LFO rate, waveform, depth, etc. are applied via parameter names
        // like "lfo_1_rate", "lfo_1_waveform", etc. in the settings section.
        // This function handles any LFO-specific data not covered by settings.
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
        uint32_t sextet[4] = {0, 0, 0, 0};
        for (int j = 0; j < 4 && i + j < b64.size(); ++j) {
            const char* pos = strchr(alphabet, b64[i + j]);
            if (pos) sextet[j] = static_cast<uint32_t>(pos - alphabet);
        }
        bytes.push_back(static_cast<uint8_t>((sextet[0] << 2) | (sextet[1] >> 4)));
        if (i + 2 < b64.size() && b64[i + 2] != '=')
            bytes.push_back(static_cast<uint8_t>(((sextet[1] & 0xF) << 4) | (sextet[2] >> 2)));
        if (i + 3 < b64.size() && b64[i + 3] != '=')
            bytes.push_back(static_cast<uint8_t>(((sextet[2] & 0x3) << 6) | sextet[3]));
    }

    std::vector<float> out;
    out.reserve(bytes.size() / 2);
    for (size_t i = 0; i + 1 < bytes.size(); i += 2) {
        int16_t s = static_cast<int16_t>(bytes[i] | (bytes[i + 1] << 8));
        out.push_back(s / 32768.0f);
    }
    return out;
}

} // namespace spectral