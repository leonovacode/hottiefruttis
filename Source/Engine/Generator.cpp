#include "Generator.h"
#include "Dsp.h"
#include <cstdio>
#include <initializer_list>

namespace hf {

Ranges rangesFor(int cat) {
    Ranges r;
    auto S = [&](int id, float lo, float hi) { r[(size_t) id] = {lo, hi}; };
    // ---- base: SYNTH
    S(P::Wave, 0, 1);       S(P::Oct, .5f, .5f);     S(P::FmRatio, 0, 1);    S(P::FmAmt, 0, .35f);
    S(P::FmDecay, .2f, .7f); S(P::PD, 0, .45f);      S(P::Shape, 0, .3f);    S(P::Detune, .1f, .5f);
    S(P::Noise, 0, .05f);   S(P::Sub, 0, .25f);      S(P::Cutoff, .5f, .9f); S(P::Reso, .05f, .4f);
    S(P::Formant, 0, 1);    S(P::FormantMix, 0, .35f); S(P::FEnv, .1f, .5f); S(P::FDecay, .3f, .7f);
    S(P::PitchEnv, 0, 0);   S(P::Attack, .02f, .2f); S(P::Decay, .35f, .6f); S(P::Sustain, .3f, .9f);
    S(P::Release, .3f, .55f); S(P::LfoRate, .1f, .6f); S(P::LfoDepth, 0, .5f); S(P::Lfo2Rate, .2f, .6f);
    S(P::Lfo2Depth, 0, .25f); S(P::Ring, 0, .15f);   S(P::Crush, 0, .1f);   S(P::FShift, .5f, .5f);
    S(P::Drive, 0, .3f);    S(P::Chorus, .1f, .5f);  S(P::Space, .1f, .5f);
    S(P::SampleMix, 0, 0);  S(P::SampleGrain, 0, 0); S(P::SampleStart, 0, 0);

    switch (cat) {
    case Cat::Pluck:
        S(P::Attack, 0, .03f); S(P::Decay, .25f, .5f); S(P::Sustain, 0, .05f); S(P::Release, .2f, .45f);
        S(P::FEnv, .45f, .85f); S(P::FDecay, .2f, .45f); S(P::FmAmt, .1f, .5f); S(P::FmDecay, .1f, .35f);
        S(P::Cutoff, .35f, .7f); S(P::Reso, .1f, .5f); S(P::Ring, 0, .35f); S(P::Noise, 0, .08f);
        S(P::Chorus, 0, .3f); S(P::PitchEnv, 0, .12f); S(P::Oct, .5f, .75f);
        break;
    case Cat::Bass:
        S(P::Oct, .2f, .3f); S(P::Sub, .3f, .7f); S(P::Detune, 0, .2f); S(P::Cutoff, .3f, .6f);
        S(P::Reso, .1f, .5f); S(P::Drive, .2f, .6f); S(P::Attack, 0, .05f); S(P::Decay, .4f, .6f);
        S(P::Sustain, .5f, .9f); S(P::Release, .15f, .35f); S(P::Space, 0, .1f); S(P::Chorus, 0, .15f);
        S(P::Wave, 0, .6f); S(P::FmAmt, 0, .4f); S(P::Shape, .1f, .5f); S(P::FEnv, .2f, .6f);
        break;
    case Cat::Pad:
        S(P::Attack, .5f, .85f); S(P::Release, .6f, .85f); S(P::Sustain, .6f, 1); S(P::Detune, .3f, .8f);
        S(P::Cutoff, .4f, .75f); S(P::LfoDepth, .2f, .7f); S(P::LfoRate, .1f, .4f); S(P::Space, .4f, .9f);
        S(P::Chorus, .3f, .7f); S(P::Drive, 0, .15f); S(P::FmAmt, 0, .2f); S(P::Noise, 0, .1f);
        S(P::FormantMix, .1f, .5f); S(P::Sub, 0, .2f); S(P::Oct, .5f, .7f); S(P::Decay, .5f, .8f);
        break;
    case Cat::Lead:
        S(P::Oct, .5f, .75f); S(P::Cutoff, .55f, .9f); S(P::Reso, .1f, .4f); S(P::Attack, 0, .15f);
        S(P::Sustain, .6f, 1); S(P::Release, .2f, .4f); S(P::Lfo2Depth, .1f, .35f); S(P::Lfo2Rate, .5f, .65f);
        S(P::Detune, .1f, .4f); S(P::PD, 0, .4f); S(P::Shape, 0, .3f); S(P::Chorus, .1f, .4f);
        S(P::Space, .1f, .4f); S(P::FormantMix, 0, .4f); S(P::Drive, .1f, .4f);
        break;
    case Cat::Texture:
        S(P::Noise, .1f, .5f); S(P::Attack, .3f, .8f); S(P::Release, .4f, .8f); S(P::Sustain, .4f, 1);
        S(P::Detune, .4f, 1); S(P::Ring, .1f, .6f); S(P::Crush, 0, .3f); S(P::LfoDepth, .3f, .9f);
        S(P::Lfo2Depth, .2f, .6f); S(P::Cutoff, .4f, .85f); S(P::FormantMix, .2f, .7f); S(P::Space, .3f, .8f);
        S(P::Shape, .1f, .5f); S(P::Decay, .5f, .8f);
        break;
    case Cat::Fx:
        S(P::FmAmt, .3f, .8f); S(P::Decay, .5f, .75f); S(P::Sustain, 0, .2f); S(P::Release, .5f, .8f);
        S(P::Attack, 0, .3f); S(P::FEnv, .4f, 1); S(P::FDecay, .4f, .8f); S(P::Lfo2Depth, .4f, 1);
        S(P::Lfo2Rate, .4f, .9f); S(P::Crush, .1f, .5f); S(P::Ring, .2f, .7f); S(P::Noise, .05f, .4f);
        S(P::Space, .3f, .8f); S(P::Oct, .5f, .75f); S(P::PitchEnv, .1f, .6f); S(P::FmDecay, .2f, .7f);
        break;
    case Cat::Percussion:
        S(P::Attack, 0, .01f); S(P::Decay, .2f, .45f); S(P::Sustain, 0, 0); S(P::Release, .1f, .3f);
        S(P::FEnv, .6f, 1); S(P::FDecay, .15f, .4f); S(P::FmAmt, .3f, .8f); S(P::FmDecay, .05f, .25f);
        S(P::Noise, .15f, .6f); S(P::Cutoff, .4f, .85f); S(P::Reso, .1f, .5f); S(P::Ring, .1f, .6f);
        S(P::Sub, .2f, .6f); S(P::Oct, .3f, .5f); S(P::Drive, .1f, .5f); S(P::Crush, 0, .3f);
        S(P::Space, 0, .3f); S(P::Shape, .1f, .5f); S(P::PitchEnv, .3f, .9f);
        break;
    default: break; // SYNTH
    }
    return r;
}

static float draw(Rng& r, Range g) {
    float u = r.uni();
    if (r.uni() < 0.65f) u = 0.5f * (u + r.uni());      // bias toward the centre of each range
    return g.lo + (g.hi - g.lo) * u;
}

static std::string makeName(int cat, Rng& r, uint32_t seed) {
    static const char* words[] = {"Glass", "Syrup", "Chrome", "Bubble", "Plastic", "Mist", "Vapor", "Gloss",
                                  "Neon", "Foam", "Mirror", "Lemon", "Pearl", "Static", "Jelly", "Silk"};
    static const char* titles[Cat::Count] = {"Synth", "Pluck", "Bass", "Pad", "Lead", "Texture", "FX", "Perc"};
    char buf[64];
    std::snprintf(buf, sizeof buf, "%s %s %02X", words[r.next() % 16], titles[cat], (unsigned) (seed & 0xff));
    return buf;
}

Patch generate(int cat, uint32_t seed) {
    if (cat < 0 || cat >= Cat::Count) cat = Cat::Synth;
    Rng r(hash32(seed) | 1u);
    const Ranges R = rangesFor(cat);
    Patch p = Patch::defaults();
    p.category = cat; p.seed = seed;
    for (int i = 0; i < kNumParams; ++i) p.v[(size_t) i] = draw(r, R[(size_t) i]);

    // probability that the "extreme" effects stay OFF, per category
    static const float offRing[Cat::Count]  = {.6f, .4f, .75f, .75f, .7f, .2f, .15f, .4f};
    static const float offCrush[Cat::Count] = {.8f, .8f, .85f, .9f, .85f, .5f, .3f, .6f};
    static const float offShift[Cat::Count] = {.85f, .85f, .9f, .85f, .85f, .5f, .3f, .8f};
    if (r.uni() < offRing[cat]) p.v[P::Ring] = 0.f;
    if (r.uni() < offCrush[cat]) p.v[P::Crush] = 0.f;
    p.v[P::FShift] = 0.5f;
    if (r.uni() >= offShift[cat]) p.v[P::FShift] = 0.5f + (r.uni() < .5f ? -1.f : 1.f) * r.range(.08f, .35f);

    // taste rules: avoid harsh stacking
    if (p.v[P::FmAmt] > 0.3f) { p.v[P::Shape] *= 0.5f; p.v[P::Drive] *= 0.6f; }
    if (p.v[P::Cutoff] < 0.4f && p.v[P::Reso] > 0.4f) p.v[P::Reso] = 0.4f;
    if (p.v[P::Ring] > 0.3f) p.v[P::Reso] = std::min(p.v[P::Reso], 0.35f);
    if (cat != Cat::Percussion && cat != Cat::Fx) p.v[P::Noise] = std::min(p.v[P::Noise], 0.35f);

    p.name = makeName(cat, r, seed);
    return p;
}

Patch regenerate(const Patch& cur, uint32_t seed) {
    Patch g = generate(cur.category, seed);
    for (int id : {(int) P::Wave, (int) P::Oct, (int) P::FmRatio, (int) P::Sub, (int) P::Formant})
        g.v[(size_t) id] = cur.v[(size_t) id];
    g.v[P::SampleMix] = cur.v[P::SampleMix];
    g.v[P::SampleGrain] = cur.v[P::SampleGrain];
    g.v[P::SampleStart] = cur.v[P::SampleStart];
    return g;
}

Patch mutate(const Patch& cur, float amount, uint32_t seed) {
    Rng r(hash32(seed) | 1u);
    Patch p = cur;
    p.seed = seed;
    for (int i = 0; i < kNumParams; ++i) {
        if (i == P::SampleMix || i == P::SampleStart) continue;
        if (i == P::Oct && amount < 0.5f) continue;
        if (i == P::FShift) { if (std::fabs(p.v[i] - 0.5f) < 0.03f) continue; }
        p.v[(size_t) i] = clamp01(p.v[(size_t) i] + r.bi() * amount * 0.5f);
    }
    if (p.name.empty() || p.name.back() != '\'') p.name += "'";
    return p;
}

Patch randomizeGroups(const Patch& cur, uint32_t groups, uint32_t seed) {
    const Patch g = generate(cur.category, seed);
    Patch p = cur;
    auto copy = [&](std::initializer_list<int> ids) { for (int id : ids) p.v[(size_t) id] = g.v[(size_t) id]; };
    if (groups & GOsc)    copy({P::Wave, P::Oct, P::FmRatio, P::FmAmt, P::FmDecay, P::PD, P::Shape, P::Detune, P::Noise, P::Sub, P::Ring, P::PitchEnv});
    if (groups & GFilter) copy({P::Cutoff, P::Reso, P::Formant, P::FormantMix, P::FEnv, P::FDecay});
    if (groups & GEnv)    copy({P::Attack, P::Decay, P::Sustain, P::Release});
    if (groups & GMod)    copy({P::LfoRate, P::LfoDepth, P::Lfo2Rate, P::Lfo2Depth});
    if (groups & GFx)     copy({P::Crush, P::FShift, P::Drive, P::Chorus, P::Space});
    p.seed = seed;
    return p;
}

Patch fromSample(const Patch& cur, const SampleInfo& si, SampleMode mode, uint32_t seed) {
    Rng r(hash32(seed) | 1u);
    Patch p = generate(cur.category, seed);
    auto set = [&](int id, float lo, float hi) { p.v[(size_t) id] = r.range(lo, hi); };
    // always: sample envelope follows the material
    const float dec = clamp01(std::log(std::max(si.decaySec, 0.05f) / 0.02f) / std::log(200.f));
    if (si.percussive) { set(P::Attack, 0, 0.01f); p.v[P::Decay] = clamp01(dec + 0.1f); p.v[P::Sustain] = 0.f; }
    else { p.v[P::Sustain] = 0.8f; }
    p.v[P::SampleStart] = r.range(0.f, 0.3f);
    switch (mode) {
    case SampleMode::Similar:
        set(P::SampleMix, .8f, .95f); p.v[P::SampleGrain] = 0.f;
        p.v[P::Cutoff] = clampf(.45f + si.brightness * .45f, 0.f, 1.f);
        p.v[P::Drive] *= 0.4f; p.v[P::Ring] = 0; p.v[P::Crush] = 0; p.v[P::FShift] = .5f; p.v[P::Noise] = 0;
        break;
    case SampleMode::Mutate:
        set(P::SampleMix, .6f, .8f); set(P::SampleGrain, .3f, .6f); set(P::FmAmt, .1f, .3f);
        break;
    case SampleMode::Extreme:
        set(P::SampleMix, .5f, .8f); set(P::SampleGrain, .6f, 1.f); set(P::Crush, .3f, .8f);
        p.v[P::FShift] = r.uni() < .5f ? r.range(.15f, .3f) : r.range(.7f, .85f);
        set(P::Ring, .3f, .7f); set(P::Drive, .4f, .8f); set(P::Shape, .3f, .7f);
        break;
    case SampleMode::Liquid:
        set(P::SampleMix, .6f, .9f); set(P::SampleGrain, .3f, .6f); set(P::LfoDepth, .5f, .9f);
        set(P::FormantMix, .4f, .8f); set(P::Chorus, .5f, .9f); set(P::Space, .4f, .8f);
        set(P::PD, .2f, .5f); set(P::Cutoff, .5f, .8f);
        break;
    case SampleMode::Metallic:
        set(P::SampleMix, .4f, .7f); set(P::SampleGrain, 0.f, .3f); set(P::Ring, .5f, .9f);
        set(P::FmAmt, .3f, .6f); set(P::FmRatio, .6f, 1.f); set(P::Reso, .4f, .7f);
        set(P::Cutoff, .6f, .95f); set(P::Shape, .2f, .5f);
        break;
    }
    static const char* tag[] = {"Similar", "Mutate", "Extreme", "Liquid", "Metallic"};
    p.name = std::string("Sample ") + tag[(int) mode] + " " + p.name.substr(p.name.size() >= 2 ? p.name.size() - 2 : 0);
    return p;
}

void applyMacros(const float* base, uint32_t seed, const Macros& m, float* out) {
    struct W { int macro, param; float w; };
    static const W table[] = {
        {M::Liquid, P::LfoDepth, .5f}, {M::Liquid, P::LfoRate, .1f}, {M::Liquid, P::FormantMix, .4f},
        {M::Liquid, P::Formant, .3f}, {M::Liquid, P::Chorus, .4f}, {M::Liquid, P::Reso, .15f},
        {M::Liquid, P::PD, .2f}, {M::Liquid, P::Cutoff, -.1f}, {M::Liquid, P::Lfo2Depth, .2f},

        {M::Metallic, P::FmAmt, .35f}, {M::Metallic, P::FmRatio, .35f}, {M::Metallic, P::Ring, .5f},
        {M::Metallic, P::Reso, .25f}, {M::Metallic, P::Wave, .3f}, {M::Metallic, P::Cutoff, .1f},

        {M::Air, P::Cutoff, .3f}, {M::Air, P::Space, .5f}, {M::Air, P::Chorus, .2f}, {M::Air, P::Noise, .15f},
        {M::Air, P::Attack, .25f}, {M::Air, P::Release, .25f}, {M::Air, P::Drive, -.2f},
        {M::Air, P::Sub, -.2f}, {M::Air, P::Reso, -.1f},

        {M::Texture, P::Detune, .4f}, {M::Texture, P::Noise, .15f}, {M::Texture, P::Shape, .3f},
        {M::Texture, P::Lfo2Depth, .3f}, {M::Texture, P::FmAmt, .15f}, {M::Texture, P::Chorus, .2f},

        {M::Digital, P::Crush, .6f}, {M::Digital, P::FShift, .5f}, {M::Digital, P::PD, .4f}, {M::Digital, P::FmAmt, .2f},

        {M::Movement, P::LfoDepth, .6f}, {M::Movement, P::Lfo2Depth, .4f}, {M::Movement, P::LfoRate, .3f},
        {M::Movement, P::Lfo2Rate, .2f}, {M::Movement, P::FEnv, .2f}, {M::Movement, P::Chorus, .1f},

        {M::Distortion, P::Drive, .7f}, {M::Distortion, P::Shape, .4f}, {M::Distortion, P::Crush, .1f},
    };
    for (int i = 0; i < kNumParams; ++i) out[i] = base[i];
    for (const W& w : table) out[w.param] += m[(size_t) w.macro] * w.w;

    const float mu = m[M::Mutation];
    if (mu > 0.001f) {
        for (int i = 0; i < kNumParams; ++i) {
            if (i == P::Oct || i == P::SampleMix || i == P::SampleStart || i == P::SampleGrain) continue;
            const float u = (float) hash32(seed * 2654435761u + (uint32_t) i * 97u) / 4294967296.f;
            out[i] += (u * 2.f - 1.f) * 0.4f * mu;
        }
    }
    for (int i = 0; i < kNumParams; ++i) out[i] = clamp01(out[i]);
}

} // namespace hf
