#include "spectral/modulation_connection_processor.h"
#include "spectral/common.h"
#include <cmath>

namespace spectral {

ModulationConnectionProcessor::ModulationConnectionProcessor() = default;

void ModulationConnectionProcessor::setConnection(int idx, const ModulationConnection& conn) {
    if (idx >= 0 && idx < kMaxConnections) {
        connections[idx] = conn;
        active[idx] = !conn.bypass;
    }
}

void ModulationConnectionProcessor::resolveConnections(
    const std::unordered_map<std::string, Output*>& sources,
    const std::unordered_map<std::string, Input*>& dests) {

    for (int i = 0; i < kMaxConnections; ++i) {
        if (!active[i]) continue;

        auto src_it = sources.find(connections[i].source_name);
        auto dst_it = dests.find(connections[i].dest_name);

        if (src_it != sources.end() && dst_it != dests.end()) {
            connections[i].source_output = src_it->second;
            connections[i].dest_input = dst_it->second;
        } else {
            active[i] = false;
        }
    }
}

float ModulationConnectionProcessor::applyCurve(float value, float power) const {
    if (power == 0.0f) return value;
    bool neg = value < 0.0f;
    float abs_val = std::abs(value);
    float curved = std::pow(abs_val, 1.0f + power * 0.1f);
    return neg ? -curved : curved;
}

void ModulationConnectionProcessor::process(int num_frames) {
    for (int i = 0; i < kMaxConnections; ++i) {
        if (!active[i]) continue;

        ModulationConnection& conn = connections[i];
        Output* src = conn.source_output;
        Input* dst = conn.dest_input;

        if (!src || !dst) continue;

        float src_val = src->data()[0][0];

        if (conn.bipolar) {
            src_val = src_val * 2.0f - 1.0f;
        }

        src_val = applyCurve(src_val, conn.power);
        src_val *= conn.amount;

        if (!conn.line_mapping.points.empty()) {
            src_val = conn.line_mapping.getValue(src_val);
        }

        float current_offset = dst->offset;
        dst->offset = current_offset + src_val;
    }
}

} // namespace spectral