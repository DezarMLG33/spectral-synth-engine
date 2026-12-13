#include "spectral/parameter_registry.h"
#include "spectral/common.h"
#include <fstream>

namespace spectral {

bool ParameterRegistry::loadFromFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return false;

    try {
        json_data = nlohmann::json::parse(file);

        if (json_data.find("expanded_parameters") != json_data.end()) {
            for (const auto& p : json_data["expanded_parameters"]) {
                ParamInfo info;
                info.name = p["name"];
                info.min = p["min"];
                info.max = p["max"];
                info.default_val = p["default"];
                info.scale = p["value_scale"];
                info.units = p["display_units"];
                info.display_name = p["display_name"];

                if (p.find("string_lookup") != p.end()) {
                    for (const auto& s : p["string_lookup"]) {
                        info.string_lookup.push_back(s);
                    }
                }

                param_info[info.name] = std::move(info);
            }
        }
        return true;
    } catch (...) {
        return false;
    }
}

const ParameterRegistry::ParamInfo* ParameterRegistry::getInfo(const std::string& name) const {
    auto it = param_info.find(name);
    return (it != param_info.end()) ? &it->second : nullptr;
}

void ParameterRegistry::createControls(std::unordered_map<std::string, Value*>& controls) {
    for (auto& [name, info] : param_info) {
        Value* v = new Value(info.default_val);
        controls[name] = v;
    }
}

} // namespace spectral