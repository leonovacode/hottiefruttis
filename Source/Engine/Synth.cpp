#include "Synth.h"

namespace hf {

void Synth::prepare(double sr) {
    for (int i = 0; i < kMaxVoices; ++i) voices_[(size_t) i].prepare((float) sr, 0x9e3779b9u * (uint32_t) (i + 1));
    fx_.prepare(sr);
    snap_ = true;
}

void Synth::setTarget(const float* e) {
    for (int i = 0; i < kNumParams; ++i) target_[(size_t) i] = e[i];
    if (snap_) { smooth_ = target_; snap_ = false; }
}

void Synth::noteOn(int note, float vel) {
    int idx = -1;
    for (int i = 0; i < maxVoices_; ++i) if (!voices_[(size_t) i].active()) { idx = i; break; }
    if (idx < 0) {                       // steal: quietest releasing voice, otherwise oldest
        float best = 1e9f;
        for (int i = 0; i < maxVoices_; ++i)
            if (voices_[(size_t) i].releasing() && voices_[(size_t) i].level() < best) { best = voices_[(size_t) i].level(); idx = i; }
        if (idx < 0) {
            uint32_t oldest = 0xffffffffu;
            for (int i = 0; i < maxVoices_; ++i)
                if (voices_[(size_t) i].order() < oldest) { oldest = voices_[(size_t) i].order(); idx = i; }
        }
    }
    if (idx >= 0) voices_[(size_t) idx].noteOn(note, vel, smooth_.data(), ++counter_);
}

void Synth::noteOff(int note) {
    for (auto& v : voices_) if (v.active() && v.note() == note && !v.releasing()) v.noteOff();
}
void Synth::allNotesOff() { for (auto& v : voices_) if (v.active()) v.noteOff(); }

int Synth::activeVoices() const {
    int c = 0;
    for (auto& v : voices_) if (v.active()) ++c;
    return c;
}

void Synth::render(float* L, float* R, int n) {
    for (int i = 0; i < n; ++i) { L[i] = 0.f; R[i] = 0.f; }
    for (int off = 0; off < n; off += 32) {
        const int c = std::min(32, n - off);
        for (int i = 0; i < kNumParams; ++i) smooth_[(size_t) i] += (target_[(size_t) i] - smooth_[(size_t) i]) * 0.25f;
        for (auto& v : voices_) if (v.active()) v.render(L + off, R + off, c, smooth_.data(), sample_);
    }
    fx_.process(L, R, n, smooth_.data());
    for (int i = 0; i < n; ++i) {
        float l = L[i] * gain_, r = R[i] * gain_;
        auto sc = [](float x) {
            const float a = std::fabs(x);
            if (a < 0.9f) return x;
            const float y = 0.9f + 0.1f * std::tanh((a - 0.9f) / 0.1f);
            return x < 0 ? -y : y;
        };
        L[i] = sc(l); R[i] = sc(r);
    }
}

} // namespace hf
