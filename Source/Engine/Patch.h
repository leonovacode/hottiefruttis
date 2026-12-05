// Hottie Fruttie by U2U - patch data model (no JUCE dependency)
#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace hf {

namespace P {
enum Id : int {
    Wave, Oct, FmRatio, FmAmt, FmDecay, PD, Shape, Detune, Noise, Sub,
    Cutoff, Reso, Formant, FormantMix, FEnv, FDecay, PitchEnv,
    Attack, Decay, Sustain, Release,
    LfoRate, LfoDepth, Lfo2Rate, Lfo2Depth,
    Ring, Crush, FShift, Drive, Chorus, Space,
    SampleMix, SampleGrain, SampleStart,
    Count
};
}
inline constexpr int kNumParams = P::Count;

inline constexpr const char* kParamNames[kNumParams] = {
    "Wave", "Oct", "FmRatio", "FmAmt", "FmDecay", "PD", "Shape", "Detune", "Noise", "Sub",
    "Cutoff", "Reso", "Formant", "FormantMix", "FEnv", "FDecay", "PitchEnv",
    "Attack", "Decay", "Sustain", "Release",
    "LfoRate", "LfoDepth", "Lfo2Rate", "Lfo2Depth",
    "Ring", "Crush", "FShift", "Drive", "Chorus", "Space",
    "SampleMix", "SampleGrain", "SampleStart"};

namespace Cat {
enum Id : int { Synth, Pluck, Bass, Pad, Lead, Texture, Fx, Percussion, Count };
}
inline constexpr const char* kCategoryNames[Cat::Count] = {
    "SYNTH", "PLUCK", "BASS", "PAD", "LEAD", "TEXTURE", "FX", "PERCUSSION"};

namespace M {
enum Id : int { Liquid, Metallic, Air, Texture, Digital, Movement, Distortion, Mutation, Count };
}
inline constexpr const char* kMacroNames[M::Count] = {
    "LIQUID", "METALLIC", "AIR", "TEXTURE", "DIGITAL", "MOVEMENT", "DISTORTION", "MUTATION"};
using Macros = std::array<float, M::Count>;

// All values are normalised 0..1. Mapping to real units happens in Voice/Effects.
struct Patch {
    std::array<float, kNumParams> v{};
    int category = Cat::Synth;
    uint32_t seed = 1;
    std::string name = "Init";

    static Patch defaults() {
        Patch p;
        p.v.fill(0.f);
        p.v[P::Wave] = 0.3f;      p.v[P::Oct] = 0.5f;      p.v[P::FmRatio] = 0.3f;
        p.v[P::FmDecay] = 0.4f;   p.v[P::Cutoff] = 0.7f;   p.v[P::Reso] = 0.15f;
        p.v[P::Formant] = 0.2f;   p.v[P::FDecay] = 0.5f;   p.v[P::Attack] = 0.1f;
        p.v[P::Decay] = 0.4f;     p.v[P::Sustain] = 0.8f;  p.v[P::Release] = 0.4f;
        p.v[P::LfoRate] = 0.3f;   p.v[P::Lfo2Rate] = 0.4f; p.v[P::FShift] = 0.5f;
        return p;
    }
};

} // namespace hf
