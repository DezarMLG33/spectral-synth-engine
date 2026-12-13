#pragma once

#include "spectral/poly_values.h"
#include "spectral/common.h"
#include <vector>
#include <memory>

namespace spectral {

class Processor;
class ProcessorRouter;

struct Output {
    static constexpr int kMaxChannels = 2;

    poly_float* buffer = nullptr;
    int num_samples = 0;
    float trigger_value = 0.0f;
    int trigger_offset = -1;

    void resize(int num_frames) {
        VITAL_ASSERT(num_frames <= kMaxBufferSizeOS);
        int total_size = num_frames * kPolySize;
        if (buffer) _mm_free(buffer);
        buffer = static_cast<poly_float*>(_mm_malloc(total_size * sizeof(poly_float), 16));
        num_samples = num_frames;
        trigger_value = 0.0f;
        trigger_offset = -1;
        clear();
    }

    void clear() {
        if (buffer) {
            for (int i = 0; i < num_samples * kPolySize; ++i) {
                buffer[i] = poly_zero();
            }
        }
    }

    void free() {
        if (buffer) {
            _mm_free(buffer);
            buffer = nullptr;
        }
    }

    poly_float* data() { return buffer; }
    const poly_float* data() const { return buffer; }
    int size() const { return num_samples; }
    int channels() const { return kMaxChannels; }
};

struct Input {
    void process(poly_float* dest, int num_frames, bool control_rate) const {
        if (!source) {
            poly_float v = poly_splat(offset);
            for (int i = 0; i < num_frames; ++i) dest[i] = v;
            return;
        }

        const poly_float* src = source->data();
        float s = scale;
        float o = offset;

        if (control_rate) {
            poly_float v = poly_mul(poly_splat(s), src[0]);
            v = poly_add(v, poly_splat(o));
            for (int i = 0; i < num_frames; ++i) dest[i] = v;
        } else {
            poly_float sv = poly_splat(s);
            poly_float ov = poly_splat(o);
            for (int i = 0; i < num_frames; ++i) {
                dest[i] = poly_add(poly_mul(sv, src[i]), ov);
            }
        }
    }

    bool isControlRate() const { return source && source->trigger_offset >= 0; }

    const Output* source = nullptr;
    float scale = 1.0f;
    float offset = 0.0f;
};

class Processor {
public:
    virtual ~Processor() = default;
    virtual void process(int) {}
    virtual void setSampleRate(float) {}
    virtual void setOversampleAmount(int) {}
    virtual int numInputs() const { return 0; }
    virtual int numOutputs() const { return 0; }
    virtual Input& input(int) { static Input dummy; return dummy; }
    virtual Output& output(int) { static Output dummy; return dummy; }
    virtual bool isControlRate() const { return false; }
};

class ProcessorRouter {
public:
    ProcessorRouter() = default;
    virtual ~ProcessorRouter() = default;

    void addProcessor(std::unique_ptr<Processor> p) {
        processors.push_back(std::move(p));
    }

    void connect(Processor* src, int src_out, Processor* dst, int dst_in,
                 float scale = 1.0f, float offset = 0.0f) {
        VITAL_ASSERT(src && dst);
        VITAL_ASSERT(src_out >= 0 && src_out < src->numOutputs());
        VITAL_ASSERT(dst_in >= 0 && dst_in < dst->numInputs());
        dst->input(dst_in) = Input{&src->output(src_out), scale, offset};
    }

    void process(int num_frames);

    void setSampleRate(float sr) {
        for (auto& p : processors) p->setSampleRate(sr);
    }
    void setOversampleAmount(int amt) {
        for (auto& p : processors) p->setOversampleAmount(amt);
    }

protected:
    std::vector<std::unique_ptr<Processor>> processors;
};

class SynthModule : public ProcessorRouter {
public:
    SynthModule(int num_inputs, int num_outputs) : num_inputs_(num_inputs), num_outputs_(num_outputs) {}

    int numInputs() const { return num_inputs_; }
    int numOutputs() const { return num_outputs_; }

    struct ModSource {
        std::string name;
        Output* output = nullptr;
    };
    struct ModDestination {
        std::string name;
        Input* input = nullptr;
        float min = 0.0f, max = 1.0f;
    };

    void registerModSource(const std::string& name, Output* out) {
        mod_sources.push_back({name, out});
    }
    void registerModDestination(const std::string& name, Input* in, float min, float max) {
        mod_destinations.push_back({name, in, min, max});
    }

    const std::vector<ModSource>& getModSources() const { return mod_sources; }
    const std::vector<ModDestination>& getModDestinations() const { return mod_destinations; }

protected:
    int num_inputs_;
    int num_outputs_;
    std::vector<ModSource> mod_sources;
    std::vector<ModDestination> mod_destinations;
};

} // namespace spectral