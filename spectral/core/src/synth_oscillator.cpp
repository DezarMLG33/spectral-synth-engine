#include "spectral/synth_oscillator.h"
#include "spectral/wavetable.h"
#include "spectral/wave_frame.h"
#include "spectral/spectral_morph.h"
#include "spectral/poly_values.h"
#include "spectral/common.h"
#include "spectral/synth_constants.h"
#include <cmath>
#include <algorithm>

namespace spectral {

SynthOscillator::SynthOscillator() {
    for (int i = 0; i < kNumOutputs; ++i) outputs[i].resize(kMaxBufferSizeOS);
    for (int i = 0; i < kMaxUnison; ++i) {
        phase_accum[i] = 0.0f;
        phase_inc_base[i] = 0.0f;
    }
}

SynthOscillator::~SynthOscillator() {
    for (int i = 0; i < kNumOutputs; ++i) outputs[i].free();
}

void SynthOscillator::setSampleRate(float sr) {
    sample_rate = sr * oversample;
    computePhaseIncrements(0.0f);
}

void SynthOscillator::setOversampleAmount(int amt) {
    oversample = clamp(amt, 1, kMaxOversample);
    if (sample_rate > 0) setSampleRate(sample_rate / oversample);
}

void SynthOscillator::resetPhase() {
    for (int i = 0; i < kMaxUnison; ++i) voices[i].phase = 0.0f;
    for (int i = 0; i < kMaxUnison; ++i) phase_accum[i] = 0.0f;
}

void SynthOscillator::updateUnisonVoices() {
    // voices is now a fixed array, no resize needed

    for (int i = 0; i < unison_voices; ++i) {
        float idx = (unison_voices == 1) ? 0.0f :
                    (static_cast<float>(i) / (unison_voices - 1) - 0.5f) * 2.0f;

        float detune_amt = idx * idx * unison_detune * detune_range;
        if (idx < 0) detune_amt = -detune_amt;

        float sign = (detune_amt >= 0) ? 1.0f : -1.0f;
        detune_amt = sign * std::pow(std::abs(detune_amt), detune_power);

        voices[i].detune = detune_amt;

        float pan_spread = (unison_voices == 1) ? 0.0f :
                           idx * stereo_spread;
        voices[i].pan = clamp(pan + pan_spread, -1.0f, 1.0f);

        voices[i].level = unison_blend;
        voices[i].stack_offset = 0;
    }

    switch (stack_style) {
        case UnisonStackType::kCenterDrop12:
            if (unison_voices >= 2) voices[0].stack_offset = -12;
            if (unison_voices >= 3) voices[1].stack_offset = 12;
            break;
        case UnisonStackType::kCenterDrop24:
            if (unison_voices >= 2) voices[0].stack_offset = -24;
            if (unison_voices >= 3) voices[1].stack_offset = 24;
            break;
        case UnisonStackType::kOctave:
            for (int i = 0; i < unison_voices; ++i)
                voices[i].stack_offset = (i % 2 == 0) ? 12 : -12;
            break;
        case UnisonStackType::k2Octave:
            for (int i = 0; i < unison_voices; ++i)
                voices[i].stack_offset = (i % 3 == 0) ? 24 : (i % 3 == 1 ? 12 : -12);
            break;
        case UnisonStackType::kPowerChord:
            if (unison_voices >= 2) voices[1].stack_offset = 7;
            break;
        case UnisonStackType::k2PowerChord:
            if (unison_voices >= 2) voices[1].stack_offset = 7;
            if (unison_voices >= 3) voices[2].stack_offset = -5;
            break;
        case UnisonStackType::kMajorChord:
            if (unison_voices >= 2) voices[1].stack_offset = 4;
            if (unison_voices >= 3) voices[2].stack_offset = 7;
            break;
        case UnisonStackType::kMinorChord:
            if (unison_voices >= 2) voices[1].stack_offset = 3;
            if (unison_voices >= 3) voices[2].stack_offset = 7;
            break;
        case UnisonStackType::kHarmonics:
            for (int i = 0; i < unison_voices; ++i)
                voices[i].stack_offset = (i + 1) * 12;
            break;
        case UnisonStackType::kOddHarmonics:
            for (int i = 0; i < unison_voices; ++i)
                voices[i].stack_offset = (2 * i + 1) * 12;
            break;
        default: break;
    }
}

void SynthOscillator::computePhaseIncrements(float base_pitch) {
    float base_freq = midiToFrequency(base_pitch);

    for (int i = 0; i < unison_voices; ++i) {
        float semitone_offset = voices[i].detune + voices[i].stack_offset + transpose + tune;
        float voice_freq = base_freq * semitonesToRatio(semitone_offset);
        phase_inc_base[i] = voice_freq / sample_rate;
    }
}

float SynthOscillator::distortPhase(float phase, float amount, float spread,
                                    OscDistortionType type) const {
    return wave_frame_utils::distortPhase(phase, amount, spread, static_cast<int>(type), distortion_phase);
}

void SynthOscillator::applySpectralMorph(float* out_amps, float frame_a, float frame_b, float t) const {
    if (!wavetable || spectral_morph_type == SpectralMorphType::kNoMorph) return;

    int n = static_cast<int>(wavetable->getNumFrames());
    if (n < 2) return;

    int idx_a = clamp(static_cast<int>(frame_a), 0, n - 1);
    int idx_b = clamp(static_cast<int>(frame_b), 0, n - 1);

    const float* amps_a = wavetable->getFrequencyAmplitudes(idx_a, 0);
    const float* amps_b = wavetable->getFrequencyAmplitudes(idx_b, 0);

    if (amps_a && amps_b) {
        spectral_morph::applyMorph(spectral_morph_type, amps_a, amps_b,
                                   spectral_morph_amount * t, out_amps, kNumHarmonics);
    }
}

void SynthOscillator::processFrameFade(int num_frames) {
    if (wavetable) wavetable->processFrameFade(num_frames);
}

void SynthOscillator::process(int num_frames) {
    if (!active || !wavetable || num_frames == 0) {
        for (int o = 0; o < kNumOutputs; ++o) outputs[o].clear();
        return;
    }

    float pitch_mod = 0.0f;
    if (inputs[kPitch].source) {
        pitch_mod = inputs[kPitch].source->data()[0][0];
    }

    computePhaseIncrements(pitch_mod);

    float frame_base = wave_frame;
    float frame_spread_val = frame_spread;

    for (int f = 0; f < num_frames; ++f) {
        for (int v = 0; v < unison_voices; ++v) {
            phase_accum[v] += phase_inc_base[v];
            if (phase_accum[v] >= 1.0f) phase_accum[v] -= 1.0f;
        }

        processFrameFade(1);

        int frame_a = static_cast<int>(frame_base);
        int frame_b = (frame_a + 1) % wavetable->getNumFrames();
        float frame_frac = frame_base - frame_a;

        static thread_local float morphed_amps[kNumHarmonics];

        float left_sum = 0.0f, right_sum = 0.0f;

        for (int v = 0; v < unison_voices; ++v) {
            float phase = phase_accum[v] + voices[v].phase + phase_offset;
            phase = wrapPhase(phase);

            if (distortion_type != OscDistortionType::kNoDistortion && distortion_amount > 0.0f) {
                float spread_val = distortion_spread * ((v % 2 == 0) ? 1.0f : -1.0f);
                phase = distortPhase(phase, distortion_amount, spread_val, distortion_type);
            }

            if (random_phase > 0.0f) {
                phase += (static_cast<float>(v) * 0.1234567f + random_phase * 0.789f) - std::floor(phase + 0.5f);
                phase = wrapPhase(phase);
            }

            float frame_idx_a = frame_base + frame_spread_val * ((v % 2 == 0) ? 1.0f : -1.0f);
            frame_idx_a = clamp(frame_idx_a, 0.0f, static_cast<float>(wavetable->getNumFrames() - 1));
            int f_a = static_cast<int>(frame_idx_a);
            int f_b = (f_a + 1) % wavetable->getNumFrames();
            float f_frac = frame_idx_a - f_a;

            float morph_t = f_frac;
            if (spectral_unison && spectral_morph_type != SpectralMorphType::kNoMorph) {
                applySpectralMorph(morphed_amps, f_a, f_b, morph_t);
            }

            float sample = 0.0f;
            if (spectral_unison && spectral_morph_type != SpectralMorphType::kNoMorph) {
                sample = wavetable->lookup(phase, f_a) * (1.0f - f_frac) +
                         wavetable->lookup(phase, f_b) * f_frac;
            } else {
                sample = wavetable->lookup(phase, f_a) * (1.0f - f_frac) +
                         wavetable->lookup(phase, f_b) * f_frac;
            }

            float voice_level = sample * level * voices[v].level;
            float p = voices[v].pan;
            float gain_l = std::sqrt((1.0f - p) * 0.5f);
            float gain_r = std::sqrt((1.0f + p) * 0.5f);

            left_sum  += voice_level * gain_l;
            right_sum += voice_level * gain_r;
        }

        float blend = unison_blend;
        left_sum  = left_sum  * blend + (left_sum  / unison_voices) * (1.0f - blend);
        right_sum = right_sum * blend + (right_sum / unison_voices) * (1.0f - blend);

        poly_float out = _mm_set_ps(0, 0, right_sum, left_sum);
        outputs[kAudioOut].data()[f] = out;

        float avg_phase = 0.0f;
        for (int v = 0; v < unison_voices; ++v) avg_phase += phase_accum[v];
        avg_phase /= unison_voices;
        outputs[kPhaseOut].data()[f] = poly_splat(avg_phase);

        float avg_freq = 0.0f;
        for (int v = 0; v < unison_voices; ++v) avg_freq += phase_inc_base[v] * sample_rate;
        avg_freq /= unison_voices;
        outputs[kFreqOut].data()[f] = poly_splat(avg_freq);
    }
}

} // namespace spectral