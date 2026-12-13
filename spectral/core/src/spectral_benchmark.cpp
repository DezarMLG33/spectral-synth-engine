//==============================================================================
// spectral_benchmark — Performance benchmark for Spectral Synth Engine
//
// Measures render time (RTF) at various sample rates and oversampling factors.
//==============================================================================

#include "spectral/sound_engine.h"
#include "spectral/poly_values.h"
#include <chrono>
#include <cstdio>
#include <vector>
#include <string>
#include <iostream>

int main() {
    spectral::SoundEngine engine;

    float sample_rates[] = {44100.0f, 48000.0f, 96000.0f};
    int oversamples[] = {1, 2, 4, 8};
    double duration_sec = 2.0;

    std::printf("==============================================================================\n");
    std::printf(" Spectral Synth Engine — Performance Benchmark\n");
    std::printf("==============================================================================\n");
    std::printf("%-12s %-12s %-14s %-10s %-10s\n",
                "SampleRate", "Oversample", "Render (ms)", "RTF", "RealTimeFactor");
    std::printf("------------------------------------------------------------------------------\n");

    for (float sr : sample_rates) {
        for (int os : oversamples) {
            engine.init(sr, 32);
            engine.setOversampleAmount(os);

            // Load preset for realistic voice allocation
            engine.loadPreset("spectral/core/tests/test_preset_simple.vital");

            // Trigger notes for realistic CPU load
            engine.noteOn(60, 0.8f);
            engine.noteOn(64, 0.6f);
            engine.noteOn(67, 0.6f);

            int total_frames = static_cast<int>(duration_sec * sr);
            int block_size = 256;

            auto start = std::chrono::high_resolution_clock::now();
            int frames_done = 0;
            while (frames_done < total_frames) {
                int frames_this_block = std::min(block_size, total_frames - frames_done);
                engine.process(frames_this_block);
                frames_done += frames_this_block;
            }
            auto end = std::chrono::high_resolution_clock::now();

            engine.noteOff(60, 0.8f);
            engine.noteOff(64, 0.6f);
            engine.noteOff(67, 0.6f);

            double render_ms = std::chrono::duration<double, std::milli>(end - start).count();
            double real_time_ms = duration_sec * 1000.0;
            double rtf = render_ms / real_time_ms;

            std::printf("%-12.0f %-12d %-14.2f %-10.4f %-10s\n",
                        sr, os, render_ms, rtf,
                        (rtf < 1.0) ? "FAST" : "SLOW");
        }
    }

    std::printf("------------------------------------------------------------------------------\n");
    std::printf(" Benchmark complete. RTF < 1.0 = real-time capable.\n");
    std::printf("==============================================================================\n");

    return 0;
}
