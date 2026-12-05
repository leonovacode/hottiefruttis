// Constrained, category-aware sound generation + macros (no JUCE dependency).
#pragma once
#include <array>
#include "Patch.h"
#include "SampleData.h"

namespace hf {

struct Range { float lo, hi; };
using Ranges = std::array<Range, kNumParams>;

enum Group : uint32_t { GOsc = 1, GFilter = 2, GEnv = 4, GMod = 8, GFx = 16, GAll = 31 };
enum class SampleMode { Similar, Mutate, Extreme, Liquid, Metallic };

Ranges rangesFor(int category);

Patch generate(int category, uint32_t seed);                      // GENERATE
Patch regenerate(const Patch& cur, uint32_t seed);                // REGENERATE: keeps oscillator core, re-rolls the rest
Patch mutate(const Patch& cur, float amount, uint32_t seed);      // MUTATE: small committed random walk
Patch randomizeGroups(const Patch& cur, uint32_t groups, uint32_t seed); // RANDOMIZE selected groups
Patch fromSample(const Patch& cur, const SampleInfo& info, SampleMode mode, uint32_t seed);

// Non-destructive macro layer. base: kNumParams floats. out: kNumParams floats in 0..1.
void applyMacros(const float* base, uint32_t patchSeed, const Macros& m, float* out);

} // namespace hf
