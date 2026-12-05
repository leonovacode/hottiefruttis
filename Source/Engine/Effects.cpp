#include "Effects.h"

namespace hf {

const float Hilbert::kA[4] = {0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f};
const float Hilbert::kB[4] = {0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f};

void Hilbert::process(float x, float& I, float& Q) {
    // measured: delayed input through the "A" chain, undelayed input through the "B" chain
    // gives ~49 dB image rejection (see Tests/engine_test.cpp, check [2])
    float u = delay_;
    delay_ = x;
    for (auto& s : a_) u = s.run(u);
    I = u;
    float t = x;
    for (auto& s : b_) t = s.run(t);
    Q = t;
}

void FxChain::prepare(double sampleRate) {
    sr_ = (float) sampleRate;
    int size = 1;
    while ((float) size < sr_ * 0.05f) size <<= 1;
    chL_.assign((size_t) size, 0.f); chR_.assign((size_t) size, 0.f);
    chMask_ = size - 1; chW_ = 0;
    static const int combLen[4] = {1116, 1188, 1277, 1356};
    static const int apLen[2] = {556, 441};
    const float sc = sr_ / 44100.f;
    for (int i = 0; i < 4; ++i) {
        combL_[i].init((int) (combLen[i] * sc));
        combR_[i].init((int) ((combLen[i] + 23) * sc));
    }
    for (int i = 0; i < 2; ++i) { apL_[i].init((int) (apLen[i] * sc)); apR_[i].init((int) ((apLen[i] + 23) * sc)); }
    hL_ = Hilbert(); hR_ = Hilbert(); shiftPh_ = 0; holdCnt_ = 0;
}

void FxChain::process(float* L, float* R, int n, const float* p) {
    const float shiftN = (p[P::FShift] - 0.5f) * 2.f;
    const bool doShift = std::fabs(shiftN) > 0.03f;
    const float shiftInc = (shiftN < 0 ? -1.f : 1.f) * shiftN * shiftN * 500.f / sr_;

    const float crush = p[P::Crush];
    const bool doCrush = crush > 0.02f;
    const float levels = std::pow(2.f, std::max(3.f, 16.f - crush * 13.f));
    const int holdN = 1 + (int) (crush * crush * 14.f);

    const float drive = p[P::Drive];
    const bool doDrive = drive > 0.01f;
    const float dg = 1.f + drive * 9.f, dcomp = 1.f / (1.f + drive * 0.8f);

    const float chorus = p[P::Chorus];
    const bool doChorus = chorus > 0.02f && !chL_.empty();
    const float space = p[P::Space];
    const bool doVerb = space > 0.02f;
    const float fb = 0.76f + space * 0.12f;

    for (int i = 0; i < n; ++i) {
        float l = L[i], r = R[i];

        if (doShift) {
            const float c = std::cos(kTwoPi * shiftPh_), s = std::sin(kTwoPi * shiftPh_);
            shiftPh_ = wrap1(shiftPh_ + shiftInc);
            float Il, Ql, Ir, Qr;
            hL_.process(l, Il, Ql);
            hR_.process(r, Ir, Qr);
            l = 0.65f * (l + (Il * c - Ql * s));
            r = 0.65f * (r + (Ir * c + Qr * s));
        }
        if (doCrush) {
            if (holdCnt_ <= 0) {
                const float st = 2.f / levels;
                heldL_ = std::floor(l / st + 0.5f) * st;
                heldR_ = std::floor(r / st + 0.5f) * st;
                holdCnt_ = holdN;
            }
            --holdCnt_;
            l = heldL_; r = heldR_;
        }
        if (doDrive) {
            l = std::tanh(l * dg) * dcomp;
            r = std::tanh(r * dg) * dcomp;
        }
        if (doChorus) {
            chL_[(size_t) chW_] = l; chR_[(size_t) chW_] = r;
            chPh1_ = wrap1(chPh1_ + 0.31f / sr_);
            chPh2_ = wrap1(chPh2_ + 0.37f / sr_);
            const float d1 = (0.012f + 0.004f * std::sin(kTwoPi * chPh1_)) * sr_;
            const float d2 = (0.012f + 0.004f * std::sin(kTwoPi * (chPh2_ + 0.25f))) * sr_;
            auto tap = [&](const std::vector<float>& b, float d) {
                const float pos = (float) chW_ - d;
                const int i0 = (int) std::floor(pos);
                const float fr = pos - (float) i0;
                return b[(size_t) (i0 & chMask_)] * (1.f - fr) + b[(size_t) ((i0 + 1) & chMask_)] * fr;
            };
            const float wl = tap(chL_, d1), wr = tap(chR_, d2);
            chW_ = (chW_ + 1) & chMask_;
            l = l * (1.f - 0.4f * chorus) + wl * 0.5f * chorus;
            r = r * (1.f - 0.4f * chorus) + wr * 0.5f * chorus;
        }
        if (doVerb) {
            const float in = (l + r) * 0.5f * 0.18f;
            float wl = 0.f, wr = 0.f;
            for (int k = 0; k < 4; ++k) { wl += combL_[k].run(in, fb, 0.3f); wr += combR_[k].run(in, fb, 0.3f); }
            for (int k = 0; k < 2; ++k) { wl = apL_[k].run(wl); wr = apR_[k].run(wr); }
            l += wl * space * 0.9f;
            r += wr * space * 0.9f;
        }
        L[i] = l; R[i] = r;
    }
}

} // namespace hf
