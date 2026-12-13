#pragma once

#include "spectral/synth_constants.h"
#include "spectral/common.h"

namespace spectral {
namespace spectral_morph {

inline void morphNone(const float* a, const float* b, float amt, float* out, int n = 1025) {
    for (int i = 0; i < n; ++i) out[i] = a[i];
}

inline void morphCrossfade(const float* a, const float* b, float amt, float* out, int n = 1025) {
    float inv = 1.0f - amt;
    for (int i = 0; i < n; ++i) out[i] = a[i] * inv + b[i] * amt;
}

inline void morph1(const float* a, const float* b, float amt, float* out, int n = 1025) {
    for (int i = 0; i < n; ++i) {
        float w = static_cast<float>(i) / (n - 1);
        float m = lerp(1.0f, w, amt);
        out[i] = a[i] * (1.0f - amt) + b[i] * amt * m;
    }
}

inline void morph2(const float* a, const float* b, float amt, float* out, int n = 1025) {
    for (int i = 0; i < n; ++i) {
        float env_a = (i > 0) ? a[i-1] : a[0];
        float env_b = (i > 0) ? b[i-1] : b[0];
        float env = lerp(env_a, env_b, amt);
        out[i] = lerp(a[i], b[i], amt) * (env > 0 ? 1.0f : 0.0f);
    }
}

inline void morph3(const float* a, const float* b, float amt, float* out, int n = 1025) {
    for (int i = 0; i < n; ++i) {
        float w = (i % 2 == 1) ? amt : (1.0f - amt);
        out[i] = a[i] * (1.0f - w) + b[i] * w;
    }
}

inline void morph4(const float* a, const float* b, float amt, float* out, int n = 1025) {
    for (int i = 0; i < n; ++i) {
        float comp = 1.0f + amt * (static_cast<float>(i) / (n - 1) - 0.5f) * 2.0f;
        out[i] = lerp(a[i], b[i], clamp(comp, 0.0f, 1.0f));
    }
}

inline void morph5(const float* a, const float* b, float amt, float* out, int n = 1025) {
    for (int i = 0; i < n; ++i) {
        int idx_a = clamp(static_cast<int>(i * (1.0f + amt * 0.5f)), 0, n - 1);
        int idx_b = clamp(static_cast<int>(i * (1.0f - amt * 0.5f)), 0, n - 1);
        out[i] = (a[idx_a] + b[idx_b]) * 0.5f;
    }
}

inline void morph6(const float* a, const float* b, float amt, float* out, int n = 1025) {
    for (int i = 0; i < n; ++i) {
        float thresh = amt * 0.5f;
        out[i] = (a[i] > thresh) ? lerp(a[i], b[i], amt) : a[i];
    }
}

inline void morph7(const float* a, const float* b, float amt, float* out, int n = 1025) {
    for (int i = 0; i < n; ++i) {
        float ratio = 1.0f + amt * 0.25f;
        int idx_a = clamp(static_cast<int>(i / ratio + 0.5f), 0, n - 1);
        int idx_b = clamp(static_cast<int>(i * ratio + 0.5f), 0, n - 1);
        out[i] = (a[idx_a] + b[idx_b]) * 0.5f;
    }
}

inline void morph8(const float* a, const float* b, float amt, float* out, int n = 1025) {
    for (int i = 0; i < n; ++i) {
        float va = a[i], vb = b[i];
        if (i > 0) { va += a[i-1]; vb += b[i-1]; }
        if (i < n-1) { va += a[i+1]; vb += b[i+1]; }
        out[i] = lerp(va * 0.333f, vb * 0.333f, amt);
    }
}

inline void morph9(const float* a, const float* b, float amt, float* out, int n = 1025) {
    for (int i = 0; i < n; ++i) {
        float w = static_cast<float>(i) / (n - 1);
        float m1 = lerp(1.0f, w, amt);
        float m2 = lerp(w, 1.0f, amt);
        out[i] = a[i] * m1 * (1.0f - amt) + b[i] * m2 * amt;
    }
}

inline void applyMorph(SpectralMorphType type, const float* a, const float* b,
                       float amt, float* out, int n = 1025) {
    switch (type) {
        case SpectralMorphType::kNoMorph:      morphNone(a, b, amt, out, n); break;
        case SpectralMorphType::kMorph:        morphCrossfade(a, b, amt, out, n); break;
        case SpectralMorphType::kMorph2:       morph1(a, b, amt, out, n); break;
        case SpectralMorphType::kMorph3:       morph2(a, b, amt, out, n); break;
        case SpectralMorphType::kMorph4:       morph3(a, b, amt, out, n); break;
        case SpectralMorphType::kMorph5:       morph4(a, b, amt, out, n); break;
        case SpectralMorphType::kMorph6:       morph5(a, b, amt, out, n); break;
        case SpectralMorphType::kMorph7:       morph6(a, b, amt, out, n); break;
        case SpectralMorphType::kMorph8:       morph7(a, b, amt, out, n); break;
        case SpectralMorphType::kMorph9:       morph8(a, b, amt, out, n); break;
        default: morphCrossfade(a, b, amt, out, n); break;
    }
}

} // namespace spectral_morph
} // namespace spectral