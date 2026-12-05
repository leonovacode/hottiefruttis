#pragma once
#include "Patch.h"
#include "Dsp.h"
#include "WaveTables.h"

namespace hf {

struct SampleView {
    const float* data = nullptr;
    int length = 0;
    float sr = 44100.f;
};

class Voice {
public:
    void prepare(float sampleRate, uint32_t seed);
    void noteOn(int note, float vel, const float* p, uint32_t order);
    void noteOff() { env_.release(); }
    void render(float* L, float* R, int n, const float* p, const SampleView& smp);

    bool active() const { return active_; }
    bool releasing() const { return env_.st == Env::Rel; }
    int note() const { return note_; }
    uint32_t order() const { return order_; }
    float level() const { return env_.v; }

private:
    struct Grain { float pos = 0; int age = 0; int len = 0; };
    void control(const float* p);
    float sampleTick(const SampleView& smp);

    float sr_ = 48000.f;
    Rng rng_;
    bool active_ = false;
    int note_ = -1;
    uint32_t order_ = 0;
    float vel_ = 0, baseFreq_ = 440.f, pan_ = 0.5f, smpRatio_ = 1.f;

    Env env_;
    float ph1_ = 0, ph2_ = 0, phMod_ = 0, phSub_ = 0, phRing_ = 0, lfoPh1_ = 0, lfoPh2_ = 0;
    float fenv_ = 0, fmEnv_ = 0;

    // control-rate cache
    float inc1_ = 0, inc2_ = 0, incMod_ = 0, incSub_ = 0, incRing_ = 0;
    float wavePos_ = 0, fmIdx_ = 0, pd_ = 0, shape_ = 0, noise_ = 0, sub_ = 0, ring_ = 0;
    float sMix_ = 0, fMix_ = 0, kF_ = 0.2f, sGrain_ = 0, sStart_ = 0, lfoMove_ = 0;
    int level_ = 0;
    bool detOn_ = false;

    SVF lp_, f1_, f2_;

    // sample playback state
    float oneShot_ = 0;
    bool smpInit_ = true;
    Grain g_[2];
    float scan_ = 0;
};

} // namespace hf
