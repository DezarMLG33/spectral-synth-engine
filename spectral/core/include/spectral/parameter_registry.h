#pragma once

#include "spectral/value.h"
#include <unordered_map>
#include <string>
#include <vector>
#include <fstream>
#include "json.h"

namespace spectral {

class ParameterRegistry {
public:
    ParameterRegistry() = default;

    bool loadFromFile(const std::string& path);

    struct ParamInfo {
        std::string name;
        float min = 0.0f, max = 1.0f, default_val = 0.0f;
        std::string scale;
        std::string units;
        std::string display_name;
        std::vector<std::string> string_lookup;
    };

    const ParamInfo* getInfo(const std::string& name) const;
    const std::unordered_map<std::string, ParamInfo>& getAllInfo() const { return param_info; }

    void createControls(std::unordered_map<std::string, Value*>& controls);

private:
    std::unordered_map<std::string, ParamInfo> param_info;
    nlohmann::json json_data;
};

} // namespace spectral