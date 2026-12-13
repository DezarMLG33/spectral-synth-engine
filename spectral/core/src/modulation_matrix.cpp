#include "spectral/modulation_matrix.h"
#include "spectral/common.h"
#include <algorithm>

namespace spectral {

ModulationMatrix::ModulationMatrix() {
    mod_processor_ = std::make_unique<ModulationConnectionProcessor>();
}

int ModulationMatrix::registerSource(const std::string& name, Output* output) {
    // Reuse existing name if already registered
    int idx = findSourceIndex(name);
    if (idx >= 0) {
        sources_[idx].output = output;
        sources_[idx].resolved = false;
        return idx;
    }
    SourceEntry entry;
    entry.name = name;
    entry.output = output;
    sources_.push_back(entry);
    return static_cast<int>(sources_.size()) - 1;
}

int ModulationMatrix::registerDestination(const std::string& name, Input* input) {
    int idx = findDestinationIndex(name);
    if (idx >= 0) {
        destinations_[idx].input = input;
        destinations_[idx].resolved = false;
        return idx;
    }
    DestinationEntry entry;
    entry.name = name;
    entry.input = input;
    destinations_.push_back(entry);
    return static_cast<int>(destinations_.size()) - 1;
}

bool ModulationMatrix::connect(int src_idx, int dst_idx, float amount,
                               float power, bool bipolar, bool stereo, bool bypass) {
    if (src_idx < 0 || src_idx >= static_cast<int>(sources_.size())) return false;
    if (dst_idx < 0 || dst_idx >= static_cast<int>(destinations_.size())) return false;

    // Check for duplicate connection
    for (auto& c : connections_) {
        if (c.src_idx == src_idx && c.dst_idx == dst_idx) {
            c.active = !bypass;
            // Update amount/power via mod processor
            ModulationConnection conn;
            conn.source_name = sources_[src_idx].name;
            conn.dest_name = destinations_[dst_idx].name;
            conn.amount = amount;
            conn.power = power;
            conn.bipolar = bipolar;
            conn.stereo = stereo;
            conn.bypass = bypass;
            mod_processor_->setConnection(c.src_idx * 100 + c.dst_idx, conn); // unique idx
            return true;
        }
    }

    Connection conn;
    conn.src_idx = src_idx;
    conn.dst_idx = dst_idx;
    conn.active = !bypass;
    connections_.push_back(conn);

    // Set up the underlying mod processor connection
    ModulationConnection mconn;
    mconn.source_name = sources_[src_idx].name;
    mconn.dest_name = destinations_[dst_idx].name;
    mconn.amount = amount;
    mconn.power = power;
    mconn.bipolar = bipolar;
    mconn.stereo = stereo;
    mconn.bypass = bypass;
    int proc_idx = static_cast<int>(connections_.size()) - 1;
    mod_processor_->setConnection(proc_idx, mconn);

    return true;
}

bool ModulationMatrix::disconnect(int src_idx, int dst_idx) {
    for (auto& c : connections_) {
        if (c.src_idx == src_idx && c.dst_idx == dst_idx) {
            c.active = false;
            mod_processor_->setConnection(src_idx * 100 + dst_idx, ModulationConnection{});
            return true;
        }
    }
    return false;
}

bool ModulationMatrix::setConnectionBypass(int src_idx, int dst_idx, bool bypass) {
    for (auto& c : connections_) {
        if (c.src_idx == src_idx && c.dst_idx == dst_idx) {
            c.active = !bypass;
            return true;
        }
    }
    return false;
}

bool ModulationMatrix::setConnectionAmount(int src_idx, int dst_idx, float amount) {
    for (auto& c : connections_) {
        if (c.src_idx == src_idx && c.dst_idx == dst_idx) {
            // Re-apply via mod processor
            ModulationConnection conn;
            conn.source_name = sources_[src_idx].name;
            conn.dest_name = destinations_[dst_idx].name;
            conn.amount = amount;
            mod_processor_->setConnection(src_idx * 100 + dst_idx, conn);
            return true;
        }
    }
    return false;
}

void ModulationMatrix::resolve() {
    // Build name->pointer maps for the underlying processor
    std::unordered_map<std::string, Output*> src_map;
    std::unordered_map<std::string, Input*> dst_map;

    for (auto& s : sources_) {
        if (s.output) {
            src_map[s.name] = s.output;
            s.resolved = true;
        }
    }
    for (auto& d : destinations_) {
        if (d.input) {
            dst_map[d.name] = d.input;
            d.resolved = true;
        }
    }

    mod_processor_->resolveConnections(src_map, dst_map);
}

void ModulationMatrix::process(int num_frames) {
    mod_processor_->process(num_frames);
}

int ModulationMatrix::getActiveConnectionCount() const {
    int count = 0;
    for (const auto& c : connections_) {
        if (c.active) count++;
    }
    return count;
}

std::vector<std::string> ModulationMatrix::getSourceNames() const {
    std::vector<std::string> names;
    for (const auto& s : sources_) names.push_back(s.name);
    return names;
}

std::vector<std::string> ModulationMatrix::getDestinationNames() const {
    std::vector<std::string> names;
    for (const auto& d : destinations_) names.push_back(d.name);
    return names;
}

int ModulationMatrix::findSourceIndex(const std::string& name) const {
    for (size_t i = 0; i < sources_.size(); ++i) {
        if (sources_[i].name == name) return static_cast<int>(i);
    }
    return -1;
}

int ModulationMatrix::findDestinationIndex(const std::string& name) const {
    for (size_t i = 0; i < destinations_.size(); ++i) {
        if (destinations_[i].name == name) return static_cast<int>(i);
    }
    return -1;
}

} // namespace spectral
