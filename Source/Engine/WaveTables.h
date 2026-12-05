// Band-limited wavetable bank: 8 frames x 6 mip levels, generated at start-up (no files on disk).
#pragma once
#include <vector>
#include "Dsp.h"

namespace hf {

class WaveTables {
public:
    static constexpr int kSize = 2048, kStride = kSize + 1, kFrames = 8, kLevels = 6;
    static const WaveTables& instance();

    static int levelFor(float freq, float sr) {
        const float allowed = 0.45f * sr / std::max(freq, 1.0f);
        if (allowed >= 192.f) return 0;
        const int k = (int) std::ceil(std::log2(192.f / allowed));
        return k > kLevels - 1 ? kLevels - 1 : k;
    }
    // framePos in [0,7], phase in [0,1)
    inline float read(int level, float framePos, float phase) const {
        int f0 = (int) framePos;
        if (f0 > kFrames - 2) f0 = kFrames - 2;
        if (f0 < 0) f0 = 0;
        const float ff = clampf(framePos - (float) f0, 0.f, 1.f);
        const float x = phase * (float) kSize;
        int i = (int) x;
        const float fr = x - (float) i;
        i &= (kSize - 1);
        const float* a = &data_[((size_t) level * kFrames + (size_t) f0) * kStride + (size_t) i];
        const float* b = a + kStride;
        const float va = a[0] + (a[1] - a[0]) * fr;
        const float vb = b[0] + (b[1] - b[0]) * fr;
        return va + (vb - va) * ff;
    }
private:
    WaveTables();
    static float harmAmp(int frame, int h);
    std::vector<float> data_;
};

} // namespace hf
