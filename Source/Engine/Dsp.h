// Small DSP building blocks. Header-only, allocation-free.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace hf {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float clamp01(float x) { return clampf(x, 0.f, 1.f); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float wrap1(float x) { return x - std::floor(x); }
// exponential map 0..1 -> [tmin, tmax]
inline float timeMap(float v, float tmin, float tmax) { return tmin * std::pow(tmax / tmin, v); }

inline uint32_t hash32(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}

struct Rng {
    uint32_t s = 1;
    explicit Rng(uint32_t seed = 1) : s(seed ? seed : 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (next() >> 8) * (1.0f / 16777216.0f); }
    float range(float a, float b) { return a + (b - a) * uni(); }
    float bi() { return uni() * 2.f - 1.f; }
};

// Zero-delay-feedback state variable filter (TPT form). k = 1/Q.
struct SVF {
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0;
    void set(float fc, float k, float sr) {
        fc = clampf(fc, 20.f, 0.45f * sr);
        const float g = std::tan(kPi * fc / sr);
        a1 = 1.f / (1.f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    inline void process(float v0, float& lp, float& bp) {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1;
        ic2 = 2.f * v2 - ic2;
        bp = v1; lp = v2;
    }
    void reset() { ic1 = ic2 = 0; }
};

// ADSR with exponential segments.
struct Env {
    enum Stage { Idle, Att, Dec, Sus, Rel };
    Stage st = Idle;
    float v = 0, aC = 0.1f, dC = 0.001f, rC = 0.001f, sus = 0.5f;

    static float coef(float seconds, float sr) {
        const float tau = std::max(seconds, 0.0005f) / 3.0f;
        return 1.f - std::exp(-1.f / (tau * sr));
    }
    void on(float a, float d, float s, float r, float sr) {
        aC = 1.f - std::exp(-1.466f / (std::max(a, 0.0005f) * sr));
        dC = coef(d, sr); rC = coef(r, sr); sus = s;
        st = Att; // v is NOT reset: stolen voices fade from their current level (no click)
    }
    void release() { if (st != Idle) st = Rel; }
    inline float tick() {
        switch (st) {
            case Att: v += (1.3f - v) * aC; if (v >= 1.f) { v = 1.f; st = Dec; } break;
            case Dec: v += (sus - v) * dC; if (std::fabs(v - sus) < 0.0005f) st = Sus; break;
            case Sus:
                v += (sus - v) * 0.002f;
                if (sus < 0.001f && v < 0.0003f) { v = 0; st = Idle; }
                break;
            case Rel: v -= v * rC; if (v < 0.0003f) { v = 0; st = Idle; } break;
            default: break;
        }
        return v;
    }
};

} // namespace hf
