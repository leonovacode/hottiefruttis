#include "Voice.h"

namespace hf {

static const float kVowel[5][2] = {{800, 1200}, {400, 2000}, {300, 2500}, {450, 800}, {325, 700}};
static const float kRatios[10] = {0.5f, 1.0f, 1.41421f, 2.0f, 2.5f, 3.0f, 3.5f, 4.0f, 5.19f, 7.07f};

static inline float ratioFor(float v) {
    int i = (int) (v * 9.999f);
    return kRatios[i < 0 ? 0 : (i > 9 ? 9 : i)];
}
static inline float pdWarp(float p, float a) {
    if (a < 0.001f) return p;
    const float x = 0.5f - 0.45f * a;
    return p < x ? 0.5f * p / x : 0.5f + 0.5f * (p - x) / (1.f - x);
}

void Voice::prepare(float sampleRate, uint32_t seed) {
    sr_ = sampleRate;
    rng_ = Rng(seed);
    active_ = false;
}

void Voice::noteOn(int note, float vel, const float* p, uint32_t order) {
    if (!active_) { lp_.reset(); f1_.reset(); f2_.reset(); }
    active_ = true;
    note_ = note; vel_ = vel; order_ = order;
    const int oct = (int) std::lround((p[P::Oct] - 0.5f) * 4.f);
    baseFreq_ = 440.f * std::pow(2.f, (float) (note - 69) / 12.f) * std::pow(2.f, (float) oct);
    smpRatio_ = std::pow(2.f, (float) (note - 60) / 12.f);
    ph1_ = 0.f; ph2_ = rng_.uni(); phMod_ = 0.f; phSub_ = 0.f; phRing_ = 0.f;
    lfoPh1_ = rng_.uni(); lfoPh2_ = rng_.uni();
    fenv_ = 1.f; fmEnv_ = 1.f;
    pan_ = 0.5f + 0.22f * rng_.bi();
    smpInit_ = true; scan_ = 0.f;
    g_[0] = Grain(); g_[1] = Grain();
    env_.on(timeMap(p[P::Attack], 0.002f, 4.f), timeMap(p[P::Decay], 0.02f, 4.f),
            p[P::Sustain], timeMap(p[P::Release], 0.02f, 6.f), sr_);
}

void Voice::control(const float* p) {
    const float dt = 16.f / sr_;
    const float lfo1 = std::sin(kTwoPi * lfoPh1_);
    const float lfo2 = std::sin(kTwoPi * lfoPh2_);
    lfoPh1_ = wrap1(lfoPh1_ + timeMap(p[P::LfoRate], 0.05f, 12.f) * dt);
    lfoPh2_ = wrap1(lfoPh2_ + timeMap(p[P::Lfo2Rate], 0.1f, 20.f) * dt);

    fenv_ *= std::exp(-dt / (timeMap(p[P::FDecay], 0.01f, 3.f) / 3.f));
    fmEnv_ *= std::exp(-dt / (timeMap(p[P::FmDecay], 0.01f, 2.f) / 3.f));
    env_.sus = p[P::Sustain];

    const float semis = lfo2 * p[P::Lfo2Depth] * 0.7f + p[P::PitchEnv] * 24.f * fmEnv_;
    const float f = baseFreq_ * std::pow(2.f, semis / 12.f);
    const float ratio = ratioFor(p[P::FmRatio]);
    inc1_ = f / sr_;
    detOn_ = p[P::Detune] > 0.01f;
    inc2_ = f * (1.f + 0.0006f + p[P::Detune] * 0.02f) / sr_;
    incMod_ = f * ratio / sr_;
    incSub_ = 0.5f * f / sr_;
    incRing_ = f * 1.41421f / sr_;
    level_ = WaveTables::levelFor(f * 1.2f, sr_);

    lfoMove_ = lfo1 * p[P::LfoDepth];
    wavePos_ = clampf((p[P::Wave] + lfoMove_ * 0.35f) * 7.f, 0.f, 7.f);
    fmIdx_ = p[P::FmAmt] * 1.5f * (0.3f + 0.7f * fmEnv_);
    pd_ = p[P::PD] * 0.95f;
    shape_ = p[P::Shape];
    noise_ = p[P::Noise] * 0.5f;
    sub_ = p[P::Sub] * 0.7f;
    ring_ = p[P::Ring];
    sMix_ = p[P::SampleMix];
    sGrain_ = p[P::SampleGrain];
    sStart_ = p[P::SampleStart];

    const float cutOct = p[P::Cutoff] * 10.f + p[P::FEnv] * fenv_ * 5.f + lfoMove_ * 2.5f
                         + 0.5f * std::log2(std::max(f, 20.f) / 261.6f);
    lp_.set(20.f * std::pow(2.f, cutOct), 2.f - 1.96f * p[P::Reso], sr_);

    fMix_ = p[P::FormantMix];
    if (fMix_ > 0.01f) {
        const float vp = clampf(p[P::Formant] + lfoMove_ * 0.15f, 0.f, 1.f) * 4.f;
        int i0 = (int) vp; if (i0 > 3) i0 = 3;
        const float fr = vp - (float) i0;
        const float F1 = kVowel[i0][0] * std::pow(kVowel[i0 + 1][0] / kVowel[i0][0], fr);
        const float F2 = kVowel[i0][1] * std::pow(kVowel[i0 + 1][1] / kVowel[i0][1], fr);
        kF_ = 0.18f;
        f1_.set(F1, kF_, sr_);
        f2_.set(F2, kF_, sr_);
    }
}

float Voice::sampleTick(const SampleView& s) {
    if (!s.data || s.length < 16) return 0.f;
    const float step = smpRatio_ * s.sr / sr_;
    const float len = (float) s.length;

    if (sGrain_ < 0.03f) {                                   // one-shot playback
        if (smpInit_) { oneShot_ = sStart_ * len * 0.9f; smpInit_ = false; }
        if (oneShot_ >= len - 2.f) return 0.f;
        const int i = (int) oneShot_;
        const float fr = oneShot_ - (float) i;
        oneShot_ += step;
        return s.data[i] + (s.data[i + 1] - s.data[i]) * fr;
    }
    // granular playback: two overlapping Hann grains, scanning start point = time-stretch-like drift
    const int grainLen = std::max(64, (int) ((0.25f - 0.22f * sGrain_) * sr_));
    float out = 0.f;
    for (int g = 0; g < 2; ++g) {
        Grain& gr = g_[g];
        if (gr.age >= gr.len) {
            const bool first = (gr.len == 0);
            gr.len = grainLen;
            gr.age = (first && g == 1) ? grainLen / 2 : 0;
            scan_ += 0.25f * (float) grainLen * (s.sr / sr_) * sGrain_;
            float pos = sStart_ * len * 0.9f + scan_ + rng_.bi() * sGrain_ * 0.15f * len + lfoMove_ * 0.1f * len;
            pos = std::fmod(pos, len - 2.f);
            if (pos < 0.f) pos += len - 2.f;
            gr.pos = pos;
        }
        const float w = 0.5f - 0.5f * std::cos(kTwoPi * (float) gr.age / (float) gr.len);
        int i = (int) gr.pos;
        if (i > s.length - 2) i = s.length - 2;
        const float fr = gr.pos - (float) i;
        out += w * (s.data[i] + (s.data[i + 1] - s.data[i]) * fr);
        gr.pos += step;
        if (gr.pos >= len - 2.f) gr.pos -= (len - 2.f);
        ++gr.age;
    }
    return out;
}

void Voice::render(float* L, float* R, int n, const float* p, const SampleView& smp) {
    if (!active_) return;
    const WaveTables& wt = WaveTables::instance();
    const float gL = std::cos(pan_ * kPi * 0.5f), gR = std::sin(pan_ * kPi * 0.5f);
    const float amp = (0.2f + 0.8f * vel_) * 0.4f;

    int i = 0;
    while (i < n) {
        control(p);
        const int c = std::min(16, n - i);
        for (int k = 0; k < c; ++k, ++i) {
            ph1_ = wrap1(ph1_ + inc1_);
            ph2_ = wrap1(ph2_ + inc2_);
            phMod_ = wrap1(phMod_ + incMod_);
            phSub_ = wrap1(phSub_ + incSub_);
            phRing_ = wrap1(phRing_ + incRing_);

            const float mod = fmIdx_ > 0.001f ? fmIdx_ * std::sin(kTwoPi * phMod_) : 0.f;
            float s = wt.read(level_, wavePos_, wrap1(pdWarp(ph1_, pd_) + mod));
            if (detOn_) s = 0.5f * (s + wt.read(level_, wavePos_, wrap1(pdWarp(ph2_, pd_) + mod)));

            if (sub_ > 0.001f) s += sub_ * std::sin(kTwoPi * phSub_);
            if (noise_ > 0.001f) s += noise_ * rng_.bi();
            if (ring_ > 0.01f) s = lerpf(s, s * std::sin(kTwoPi * phRing_) * 1.4f, ring_);
            if (shape_ > 0.01f) s = lerpf(s, std::sin(s * (1.f + shape_ * 5.f) * 1.5708f), std::min(1.f, shape_ * 2.f));
            if (sMix_ > 0.001f) s = s * (1.f - 0.5f * sMix_) + sMix_ * 1.2f * sampleTick(smp);

            float lpv, bpv;
            lp_.process(s, lpv, bpv);
            float o = lpv;
            if (fMix_ > 0.01f) {
                float l1, b1, l2, b2;
                f1_.process(s, l1, b1);
                f2_.process(s, l2, b2);
                o = lerpf(lpv, (b1 + b2) * kF_ * 1.6f, fMix_);
            }
            o *= env_.tick() * amp;
            L[i] += o * gL;
            R[i] += o * gR;
            if (env_.st == Env::Idle) { active_ = false; return; }
        }
    }
}

} // namespace hf
