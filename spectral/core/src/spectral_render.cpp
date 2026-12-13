//==============================================================================
// spectral_render — CLI renderer for Spectral Synth Engine
//
// Usage:
//   spectral_render --preset preset.vital --output out.wav --duration 5.0
//                   --sample-rate 44100 --note 60 --velocity 0.8
//
// Loads a .vital preset, triggers a MIDI note, and renders audio to a WAV file.
//==============================================================================

#include "spectral/sound_engine.h"
#include "spectral/poly_values.h"
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
#include <chrono>
#include <iostream>

//------------------------------------------------------------------------------
// Minimal WAV writer (16-bit PCM, stereo)
//------------------------------------------------------------------------------
struct WavHeader {
    char riff[4] = {'R', 'I', 'F', 'F'};
    uint32_t chunk_size = 0;
    char wave[4] = {'W', 'A', 'V', 'E'};
    char fmt[4] = {'f', 'm', 't', ' '};
    uint32_t fmt_size = 16;
    uint16_t audio_format = 1;      // PCM
    uint16_t num_channels = 2;      // stereo
    uint32_t sample_rate = 44100;
    uint32_t byte_rate = 0;
    uint16_t block_align = 0;
    uint16_t bits_per_sample = 16;
    char data[4] = {'d', 'a', 't', 'a'};
    uint32_t data_size = 0;
};

static bool writeWav(const std::string& path,
                     int sample_rate,
                     const std::vector<float>& left,
                     const std::vector<float>& right) {
    // Security H2: Reject path traversal attempts in output path
    if (path.find("..") != std::string::npos) return false;

    size_t num_samples = left.size();
    if (num_samples != right.size()) return false;

    WavHeader hdr;
    hdr.sample_rate = static_cast<uint32_t>(sample_rate);
    hdr.byte_rate = sample_rate * 2 * 2;  // 2 channels * 2 bytes
    hdr.block_align = 2 * 2;               // 2 channels * 2 bytes
    hdr.data_size = static_cast<uint32_t>(num_samples * 2 * 2);
    hdr.chunk_size = 36 + hdr.data_size;

    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) {
        std::cerr << "Error: cannot open " << path << " for writing\n";
        return false;
    }

    std::fwrite(&hdr, sizeof(hdr), 1, f);

    for (size_t i = 0; i < num_samples; ++i) {
        int16_t l = static_cast<int16_t>(left[i] * 32767.0f);
        int16_t r = static_cast<int16_t>(right[i] * 32767.0f);
        std::fwrite(&l, 2, 1, f);
        std::fwrite(&r, 2, 1, f);
    }

    std::fclose(f);
    return true;
}

//------------------------------------------------------------------------------
// Argument parsing
//------------------------------------------------------------------------------
struct Args {
    std::string preset;
    std::string output = "output.wav";
    double duration = 5.0;
    float sample_rate = 44100.0f;
    int note = 60;
    float velocity = 0.8f;
    bool list_params = false;
};

static bool parseArgs(int argc, char** argv, Args& args) {
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--preset" || a == "-p") {
            if (i + 1 < argc) args.preset = argv[++i];
            else { std::cerr << "Error: --preset needs a path\n"; return false; }
        } else if (a == "--output" || a == "-o") {
            if (i + 1 < argc) args.output = argv[++i];
            else { std::cerr << "Error: --output needs a path\n"; return false; }
        } else if (a == "--duration" || a == "-d") {
            if (i + 1 < argc) args.duration = std::stod(argv[++i]);
            else { std::cerr << "Error: --duration needs a value\n"; return false; }
        } else if (a == "--sample-rate" || a == "-r") {
            if (i + 1 < argc) args.sample_rate = std::stof(argv[++i]);
            else { std::cerr << "Error: --sample-rate needs a value\n"; return false; }
        } else if (a == "--note" || a == "-n") {
            if (i + 1 < argc) args.note = std::stoi(argv[++i]);
            else { std::cerr << "Error: --note needs a value\n"; return false; }
        } else if (a == "--velocity" || a == "-v") {
            if (i + 1 < argc) args.velocity = std::stof(argv[++i]);
            else { std::cerr << "Error: --velocity needs a value\n"; return false; }
        } else if (a == "--list-params") {
            args.list_params = true;
        } else if (a == "--help" || a == "-h") {
            std::cout << "spectral_render — Spectral Synth Engine CLI renderer\n\n"
                      << "Usage: spectral_render --preset preset.vital --output out.wav [options]\n\n"
                      << "Options:\n"
                      << "  --preset, -p PATH     Path to .vital preset file (required)\n"
                      << "  --output, -o PATH     Output WAV file (default: output.wav)\n"
                      << "  --duration, -d SEC    Render duration in seconds (default: 5.0)\n"
                      << "  --sample-rate, -r HZ  Sample rate (default: 44100)\n"
                      << "  --note, -n MIDI       MIDI note number 0-127 (default: 60 = C4)\n"
                      << "  --velocity, -v 0-1    Note velocity (default: 0.8)\n"
                      << "  --list-params         List available parameters and exit\n"
                      << "  --help, -h            Show this help\n";
            return false;
        } else {
            std::cerr << "Unknown argument: " << a << "\n";
            return false;
        }
    }
    return true;
}

int main(int argc, char** argv) {
    Args args;
    if (!parseArgs(argc, argv, args)) return 1;

    // Initialize the sound engine
    spectral::SoundEngine engine;
    engine.init(args.sample_rate, 32);

    // List parameters if requested
    if (args.list_params) {
        // The ParameterRegistry is internal; we can iterate via getControls()
        auto& controls = engine.getControls();
        std::cout << "Available parameters (" << controls.size() << "):\n";
        for (const auto& kv : controls) {
            std::cout << "  " << kv.first << " = " << kv.second->get() << "\n";
        }
        return 0;
    }

    if (args.preset.empty()) {
        std::cerr << "Error: --preset is required\n";
        return 1;
    }

    // Load preset
    if (!engine.loadPreset(args.preset)) {
        std::cerr << "Error: failed to load preset: " << args.preset << "\n";
        return 1;
    }
    std::cerr << "Loaded preset: " << args.preset << "\n";

    // Trigger a note
    engine.noteOn(args.note, args.velocity);
    std::cerr << "Note on: MIDI " << args.note << ", velocity " << args.velocity << "\n";

    // Render
    int total_frames = static_cast<int>(args.duration * args.sample_rate);
    int block_size = 256;  // kMaxBufferSize
    std::vector<float> left, right;
    left.reserve(total_frames);
    right.reserve(total_frames);

    auto start = std::chrono::high_resolution_clock::now();

    int frames_done = 0;
    while (frames_done < total_frames) {
        int frames_this_block = std::min(block_size, total_frames - frames_done);
        engine.process(frames_this_block);

        // Get output: poly_float* with 4 lanes [L0, R0, L1, R1]
        // We use lane 0 (left) and lane 1 (right) of the first stereo voice
        const spectral::poly_float* out = engine.output(0)->data();
        for (int f = 0; f < frames_this_block; ++f) {
            alignas(16) float samples[4];
            spectral::poly_store(samples, out[f]);
            left.push_back(samples[0]);
            right.push_back(samples[1]);
        }

        frames_done += frames_this_block;
    }

    auto end = std::chrono::high_resolution_clock::now();
    double render_ms = std::chrono::duration<double, std::milli>(end - start).count();
    double rtf = render_ms / (args.duration * 1000.0);

    // Release note
    engine.noteOff(args.note, args.velocity);

    // Write WAV
    if (!writeWav(args.output, static_cast<int>(args.sample_rate), left, right)) {
        return 1;
    }

    std::cerr << "Rendered " << args.duration << "s to " << args.output << "\n";
    std::cerr << "Render time: " << render_ms << " ms (RTF: " << rtf << "x)\n";

    return 0;
}
