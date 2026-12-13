#include "spectral/synth_voice_handler.h"
#include "spectral/modulation_connection_processor.h"
#include "spectral/common.h"
#include <algorithm>

namespace spectral {

SynthVoiceHandler::SynthVoiceHandler() {
    for (int i = 0; i < kMaxPolyphony - 1; ++i) {
        voices[i].init(i, 44100.0f);
    }

    mod_processor = std::make_unique<ModulationConnectionProcessor>();

    main_output.resize(kMaxBufferSizeOS);
    volume_control.set(1.0f);
    pitch_bend_range_control.set(2.0f);
    portamento_time_control.set(0.0f);
    portamento_slope_control.set(1.0f);
}

SynthVoiceHandler::~SynthVoiceHandler() {
    main_output.free();
}

void SynthVoiceHandler::setSampleRate(float sr) {
    sample_rate = sr;
    sample_time = 1.0 / sr;
    for (auto& v : voices) v.setSampleRate(sr);
    mod_processor->setSampleRate(sr);
    main_output.resize(kMaxBufferSizeOS);
}

void SynthVoiceHandler::setOversampleAmount(int amt) {
    oversample = amt;
    mod_processor->setOversampleAmount(amt);
}

void SynthVoiceHandler::setBpm(float bpm) {
    for (auto& v : voices) v.setBpm(bpm);
}

void SynthVoiceHandler::noteOn(int note, float velocity, int channel, int portamento_time) {
    Voice* voice = allocateVoice(note, velocity, channel);
    if (!voice) return;

    voice->midi_note = note;
    voice->midi_channel = channel;
    voice->velocity = velocity;
    voice->active = true;
    voice->releasing = false;
    voice->note_on_time = current_time;
    voice->age = next_voice_id++;

    // Set wavetable on oscillator 0 (default)
    if (wavetables) {
        voice->oscillators[0].setWavetable(&wavetables[0]);
    }

    for (int i = 0; i < kNumEnvelopes; ++i) voice->envelopes[i].noteOn(velocity);
    for (int i = 0; i < kNumLfos; ++i) voice->lfos[i].trigger(note, velocity);
    for (int i = 0; i < kNumRandomLfos; ++i) voice->random_lfos[i].trigger(note);

    if (portamento_time > 0) {
        float port_time = portamento_time * 0.001f;
        voice->pitch_smooth.setSmoothTime(port_time * 1000.0f);
        voice->pitch_smooth.setTarget(note);
    } else {
        voice->pitch_smooth.set(note);
    }
}

void SynthVoiceHandler::noteOff(int note, float velocity, int channel) {
    Voice* voice = findVoice(note, channel);
    if (!voice) return;

    if (voice->sustain_pedal) {
        voice->sustained = true;
        return;
    }

    voice->releasing = true;
    voice->note_off_time = current_time;

    for (int i = 0; i < kNumEnvelopes; ++i) voice->envelopes[i].noteOff();
}

void SynthVoiceHandler::pitchBend(int channel, float value) {
    float bend_range = pitch_bend_range_control.get();
    float bend_semitones = value * bend_range;

    for (auto& v : voices) {
        if (v.active && v.midi_channel == channel) {
            v.mpe_pitch_bend = bend_semitones;
            v.pitch_smooth.setTarget(v.midi_note + bend_semitones);
        }
    }
}

void SynthVoiceHandler::channelPressure(int channel, float value) {}
void SynthVoiceHandler::polyPressure(int note, int channel, float value) {}
void SynthVoiceHandler::controlChange(int channel, int cc, float value) {}
void SynthVoiceHandler::mpeNoteOn(int note, float velocity, int channel, int zone) { noteOn(note, velocity, channel); }
void SynthVoiceHandler::mpeNoteOff(int note, int channel, int zone) { noteOff(note, 0, channel); }
void SynthVoiceHandler::mpePitchBend(int channel, float value, int zone) { pitchBend(channel, value); }
void SynthVoiceHandler::mpePressure(int channel, float value, int zone) {}
void SynthVoiceHandler::mpeSlide(int channel, float value, int zone) {}
void SynthVoiceHandler::mpeLift(int channel, float value, int zone) {}

Voice* SynthVoiceHandler::allocateVoice(int note, float velocity, int channel) {
    for (auto& v : voices) {
        if (!v.active) return &v;
    }
    stealVoice(voice_priority);
    return &voices[0];
}

Voice* SynthVoiceHandler::findVoice(int note, int channel) {
    for (auto& v : voices) {
        if (v.active && v.midi_note == note && v.midi_channel == channel) return &v;
    }
    return nullptr;
}

void SynthVoiceHandler::stealVoice(VoicePriority priority) {
    Voice* victim = nullptr;
    int best_score = -1;

    for (auto& v : voices) {
        if (!v.active) continue;
        int score = 0;
        switch (priority) {
            case VoicePriority::kNewest: score = v.age; break;
            case VoicePriority::kOldest: score = -v.age; break;
            case VoicePriority::kHighest: score = v.midi_note; break;
            case VoicePriority::kLowest: score = -v.midi_note; break;
            case VoicePriority::kRoundRobin: score = v.voice_id; break;
        }
        if (score > best_score) {
            best_score = score;
            victim = &v;
        }
    }

    if (victim) releaseVoice(victim);
}

void SynthVoiceHandler::releaseVoice(Voice* voice) {
    voice->releasing = true;
    for (int i = 0; i < kNumEnvelopes; ++i) voice->envelopes[i].noteOff();
}

void SynthVoiceHandler::setParameter(const std::string& name, float value) {
    // Route to modules
    if (name == "filter_on") {
        for (auto& v : voices) {
            v.filter_on = (value != 0.0f);
        }
    }
}

float SynthVoiceHandler::getParameter(const std::string& name) const {
    if (name == "filter_on") {
        // Return state of first active voice, or false if none
        for (const auto& v : voices) {
            if (v.active) return v.filter_on ? 1.0f : 0.0f;
        }
        return voices.empty() ? 0.0f : (voices[0].filter_on ? 1.0f : 0.0f);
    }
    return 0.0f;
}

void SynthVoiceHandler::process(int num_frames) {
    current_time += num_frames * sample_time;
    frames_processed += num_frames;

    main_output.clear();

    // Process modulation connections first
    mod_processor->process(num_frames);

    // Process each active voice
    int active_count = 0;
    for (auto& v : voices) {
        if (!v.active) continue;
        active_count++;

        // Process envelopes
        for (int i = 0; i < kNumEnvelopes; ++i) {
            v.envelopes[i].processAudio(v.outputs.env_out[i].data(), num_frames);
        }

        // Process LFOs
        for (int i = 0; i < kNumLfos; ++i) {
            v.lfos[i].processAudio(v.outputs.lfo_out[i].data(), num_frames, v.midi_note + v.mpe_pitch_bend);
        }

        // Process random LFOs
        for (int i = 0; i < kNumRandomLfos; ++i) {
            v.random_lfos[i].processAudio(v.outputs.random_out[i].data(), num_frames, v.midi_note + v.mpe_pitch_bend);
        }

        // Process pitch smooth
        v.pitch_smooth.process(num_frames);
        
        // Process amplitude smooth
        v.amplitude_smooth.process(num_frames);

        // Get pitch from pitch smooth (note + bend in semitones relative to C0)
        float pitch = v.pitch_smooth.get();

        // Write pitch, level, pan to input buffers
        poly_float* pitch_buf = v.outputs.pitch_input.data();
        poly_float* level_buf = v.outputs.level_input.data();
        poly_float* pan_buf = v.outputs.pan_input.data();
        if (pitch_buf && level_buf && pan_buf) {
            float level_val = v.velocity * 0.70710678119f;
            float pan_val = 0.0f;
            for (int f = 0; f < num_frames; ++f) {
                pitch_buf[f] = poly_splat(pitch);
                level_buf[f] = poly_splat(level_val);
                pan_buf[f] = poly_splat(pan_val);
            }
        }

        // Activate and configure oscillator 0 (default to oscillator 0 for now)
        v.oscillators[0].setOn(true);
        v.oscillators[0].setTranspose(0.0f);
        
        // Connect input buffers to oscillator inputs
        v.oscillators[0].input(SynthOscillator::kPitch) = Input{&v.outputs.pitch_input, 1.0f, 0.0f};
        v.oscillators[0].input(SynthOscillator::kLevel) = Input{&v.outputs.level_input, 1.0f, 0.0f};
        v.oscillators[0].input(SynthOscillator::kPan) = Input{&v.outputs.pan_input, 1.0f, 0.0f};

        // Process oscillator
        v.oscillators[0].process(num_frames);

        // Get oscillator output
        Output& osc_out = v.oscillators[0].output(SynthOscillator::kAudioOut);
        poly_float* osc_data = osc_out.data();

        // Prepare filter input (sum of oscillators - currently just osc 0)
        // Filter will process into a temporary buffer
        poly_float filter_input[kMaxBufferSize];
        poly_float filter_output[kMaxBufferSize];
        poly_float* filter_in_data = filter_input;
        poly_float* filter_out_data = filter_output;

        if (osc_data) {
            for (int f = 0; f < num_frames; ++f) {
                filter_in_data[f] = osc_data[f];
            }
        }

        // Apply filter if enabled (disabled by default)
        if (v.filter_on) {
            // Set up filter with default parameters
            FilterState filter_state;
            filter_state.midi_cutoff = poly_splat(pitch);  // cutoff at pitch (control-rate)
            filter_state.resonance_percent = poly_splat(0.5f);
            filter_state.drive = poly_splat(1.0f);
            filter_state.gain = poly_splat(0.0f);
            filter_state.style = FilterState::k12Db;
            filter_state.pass_blend = poly_splat(0.0f);
            
            v.filter.setupFilter(filter_state);
            v.filter.processWithInput(filter_in_data, filter_out_data, num_frames);
        } else {
            // Filter disabled - pass through unchanged
            if (osc_data) {
                for (int f = 0; f < num_frames; ++f) {
                    filter_out_data[f] = osc_data[f];
                }
            }
        }

        // Apply envelope 0 (amplitude envelope) to filter output
        poly_float* env_data = v.outputs.env_out[0].data();
        poly_float* voice_out = v.outputs.audio_out.data();
        
        if (env_data && voice_out) {
            for (int f = 0; f < num_frames; ++f) {
                // Apply amplitude envelope (env 0) to filter output
                voice_out[f] = poly_mul(filter_out_data[f], env_data[f]);
            }
        }

        // Add voice output to main output
        poly_float* main_out = main_output.data();
        if (voice_out && main_out) {
            for (int f = 0; f < num_frames; ++f) {
                main_out[f] = poly_add(main_out[f], voice_out[f]);
            }
        }
    }
    

}

int SynthVoiceHandler::getActiveVoiceCount() const {
    int count = 0;
    for (auto& v : voices) if (v.active) count++;
    return count;
}

int SynthVoiceHandler::getVoiceIndex(int note, int channel) const {
    for (int i = 0; i < kMaxPolyphony - 1; ++i) {
        if (voices[i].active && voices[i].midi_note == note && voices[i].midi_channel == channel) return i;
    }
    return -1;
}

} // namespace spectral