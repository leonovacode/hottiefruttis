#pragma once
#include <array>
#include "Voice.h"
#include "Effects.h"

namespace hf {

class Synth {
public:
    static constexpr int kMaxVoices = 16;

    void prepare(double sampleRate);
    // 'effective' = patch with macros applied (see applyMacros); length kNumParams
    void setTarget(const float* effective);
    void setMaxVoices(int n) { maxVoices_ = n < 1 ? 1 : (n > kMaxVoices ? kMaxVoices : n); }
    void setLevelDb(float db) { gain_ = std::pow(10.f, db / 20.f); }
    void setSample(const SampleView& s) { sample_ = s; }

    void noteOn(int note, float velocity);
    void noteOff(int note);
    void allNotesOff();
    void render(float* L, float* R, int n);
    int activeVoices() const;

private:
    std::array<Voice, kMaxVoices> voices_;
    std::array<float, kNumParams> target_{}, smooth_{};
    FxChain fx_;
    SampleView sample_;
    int maxVoices_ = 8;
    float gain_ = 0.7f;
    uint32_t counter_ = 0;
    bool snap_ = true;
};

} // namespace hf
