#pragma once

//==============================================================================
// Modulation Matrix — High-level API for modulation routing
//
// Wraps ModulationConnectionProcessor with an ergonomic API:
//   - Register modulation sources (outputs) and destinations (inputs) by name
//   - Create connections with amount, power curve, bipolar/stereo options
//   - Resolve and process all active connections each block
//==============================================================================

#include "spectral/modulation_connection_processor.h"
#include "spectral/processor.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace spectral {

class ModulationMatrix : public Processor {
public:
    ModulationMatrix();
    ~ModulationMatrix() override = default;

    // Register a modulation source (e.g. an LFO output, envelope output)
    // Returns a handle index that can be used in connect()
    int registerSource(const std::string& name, Output* output);

    // Register a modulation destination (e.g. filter cutoff, oscillator pitch)
    int registerDestination(const std::string& name, Input* input);

    // Create a modulation connection
    // src_idx / dst_idx are handles returned by registerSource/registerDestination
    // amount: modulation depth (-1..1 typically)
    // power: curve exponent (0 = linear, positive = convex, negative = concave)
    // bipolar: if true, source is [-1,1] mapped symmetrically; if false, [0,1]
    // stereo: if true, right channel gets inverted source
    // bypass: if true, connection is disabled
    bool connect(int src_idx, int dst_idx, float amount = 1.0f,
                 float power = 0.0f, bool bipolar = false,
                 bool stereo = false, bool bypass = false);

    // Remove a connection by source/destination handles
    bool disconnect(int src_idx, int dst_idx);

    // Enable/disable a connection
    bool setConnectionBypass(int src_idx, int dst_idx, bool bypass);

    // Set connection amount
    bool setConnectionAmount(int src_idx, int dst_idx, float amount);

    // Resolve all registered sources/destinations by name to actual pointers
    // Call this after registering all sources and destinations but before process()
    void resolve();

    void process(int num_frames) override;

    int numInputs() const override { return 0; }
    int numOutputs() const override { return 0; }
    Input& input(int) override { static Input dummy; return dummy; }
    Output& output(int) override { static Output dummy; return dummy; }

    // Access the underlying processor (for advanced use)
    ModulationConnectionProcessor* getProcessor() { return mod_processor_.get(); }

    // Get number of active connections
    int getActiveConnectionCount() const;

    // List all connection source names (for debugging/UI)
    std::vector<std::string> getSourceNames() const;
    std::vector<std::string> getDestinationNames() const;

private:
    struct SourceEntry {
        std::string name;
        Output* output = nullptr;
        bool resolved = false;
    };
    struct DestinationEntry {
        std::string name;
        Input* input = nullptr;
        bool resolved = false;
    };
    struct Connection {
        int src_idx = -1;
        int dst_idx = -1;
        bool active = false;
    };

    std::unique_ptr<ModulationConnectionProcessor> mod_processor_;
    std::vector<SourceEntry> sources_;
    std::vector<DestinationEntry> destinations_;
    std::vector<Connection> connections_;

    int findSourceIndex(const std::string& name) const;
    int findDestinationIndex(const std::string& name) const;
};

} // namespace spectral
