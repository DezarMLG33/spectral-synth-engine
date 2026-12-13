#pragma once

#include "spectral/poly_values.h"
#include "spectral/processor.h"
#include "spectral/line_generator.h"
#include "spectral/synth_constants.h"
#include <vector>
#include <string>
#include <unordered_map>

namespace spectral {

struct ModulationConnection {
    std::string source_name;
    std::string dest_name;
    float amount = 0.0f;
    float power = 0.0f;
    bool bipolar = false;
    bool stereo = false;
    bool bypass = false;
    LineGenerator line_mapping;

    Output* source_output = nullptr;
    Input* dest_input = nullptr;
};

class ModulationConnectionProcessor : public Processor {
public:
    ModulationConnectionProcessor();
    ~ModulationConnectionProcessor() override = default;

    void setConnection(int idx, const ModulationConnection& conn);

    void resolveConnections(const std::unordered_map<std::string, Output*>& sources,
                            const std::unordered_map<std::string, Input*>& dests);

    void process(int num_frames) override;

    int numInputs() const override { return 0; }
    int numOutputs() const override { return 0; }
    Input& input(int) override { static Input dummy; return dummy; }
    Output& output(int) override { static Output dummy; return dummy; }

private:
    static constexpr int kMaxConnections = 64;
    ModulationConnection connections[kMaxConnections];
    bool active[kMaxConnections] = {false};

    float applyCurve(float value, float power) const;
};

} // namespace spectral