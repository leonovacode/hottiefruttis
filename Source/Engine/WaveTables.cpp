#include "WaveTables.h"

namespace hf {

static const int kHarm[WaveTables::kLevels] = {192, 96, 48, 24, 12, 6};

float WaveTables::harmAmp(int frame, int h) {
    const float fh = (float) h;
    switch (frame) {
        case 0: return h == 1 ? 1.f : 0.f;                                   // sine
        case 1: return (h & 1) ? ((((h - 1) / 2) & 1) ? -1.f : 1.f) / (fh * fh) : 0.f; // triangle
        case 2: return 1.f / fh;                                             // saw
        case 3: return (h & 1) ? 1.f / fh : 0.f;                             // square
        case 4: return std::sin(kPi * fh * 0.15f) / fh;                      // thin pulse
        case 5: { const float d = fh - 5.f; return (1.f + 3.f * std::exp(-d * d / 4.f)) / fh; } // hollow/formant
        case 6: return (((h * 7) % 5) == 0 ? 1.f : 0.15f) / std::sqrt(fh);   // metallic comb
        default: return ((h & 1) ? 1.f : -1.f) / std::sqrt(fh);              // bright buzz
    }
}

const WaveTables& WaveTables::instance() {
    static const WaveTables wt;
    return wt;
}

WaveTables::WaveTables() {
    std::vector<float> sinT(kSize);
    for (int i = 0; i < kSize; ++i) sinT[(size_t) i] = std::sin(kTwoPi * (float) i / (float) kSize);
    data_.assign((size_t) kLevels * kFrames * kStride, 0.f);

    for (int frame = 0; frame < kFrames; ++frame) {
        float scale = 1.f;
        for (int level = 0; level < kLevels; ++level) {
            float amps[200] = {};
            for (int h = 1; h <= kHarm[level]; ++h) amps[h] = harmAmp(frame, h);
            float* t = &data_[((size_t) level * kFrames + (size_t) frame) * kStride];
            float peak = 0.f;
            for (int i = 0; i < kSize; ++i) {
                float acc = 0.f;
                for (int h = 1; h <= kHarm[level]; ++h)
                    if (amps[h] != 0.f) acc += amps[h] * sinT[(size_t) ((h * i) & (kSize - 1))];
                t[i] = acc;
                peak = std::max(peak, std::fabs(acc));
            }
            if (level == 0) scale = 0.9f / std::max(peak, 1e-6f);
            for (int i = 0; i < kSize; ++i) t[i] *= scale;
            t[kSize] = t[0];
        }
    }
}

} // namespace hf
