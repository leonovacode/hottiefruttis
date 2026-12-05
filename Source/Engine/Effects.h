#pragma once
#include <vector>
#include "Patch.h"
#include "Dsp.h"

namespace hf {

// 8-pole allpass Hilbert transformer (quadrature pair) after O. Niemitalo's published design.
class Hilbert {
public:
    void process(float x, float& I, float& Q);
private:
    struct Ap {
        float a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        float run(float x) { const float y = a2 * (x + y2) - x2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; }
    };
    static const float kA[4], kB[4];
    Ap a_[4] = {{kA[0]*kA[0]}, {kA[1]*kA[1]}, {kA[2]*kA[2]}, {kA[3]*kA[3]}};
    Ap b_[4] = {{kB[0]*kB[0]}, {kB[1]*kB[1]}, {kB[2]*kB[2]}, {kB[3]*kB[3]}};
    float delay_ = 0;
};

// Master effect chain: frequency shift -> bit/rate crush -> drive -> chorus -> small reverb.
class FxChain {
public:
    void prepare(double sampleRate);
    void process(float* L, float* R, int n, const float* p);
private:
    struct Comb {
        std::vector<float> buf; int idx = 0; float store = 0;
        void init(int n) { buf.assign((size_t) std::max(n, 2), 0.f); idx = 0; store = 0; }
        float run(float in, float fb, float damp) {
            const float out = buf[(size_t) idx];
            store = out * (1.f - damp) + store * damp;
            buf[(size_t) idx] = in + store * fb;
            if (++idx >= (int) buf.size()) idx = 0;
            return out;
        }
    };
    struct Allpass {
        std::vector<float> buf; int idx = 0;
        void init(int n) { buf.assign((size_t) std::max(n, 2), 0.f); idx = 0; }
        float run(float in) {
            const float b = buf[(size_t) idx];
            const float out = -in + b;
            buf[(size_t) idx] = in + b * 0.5f;
            if (++idx >= (int) buf.size()) idx = 0;
            return out;
        }
    };
    float sr_ = 48000.f;
    Hilbert hL_, hR_;
    float shiftPh_ = 0;
    int holdCnt_ = 0; float heldL_ = 0, heldR_ = 0;
    std::vector<float> chL_, chR_; int chMask_ = 0, chW_ = 0; float chPh1_ = 0, chPh2_ = 0;
    Comb combL_[4], combR_[4]; Allpass apL_[2], apR_[2];
};

} // namespace hf
