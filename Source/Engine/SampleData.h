// Imported-sample container + cheap analysis (no JUCE dependency).
#pragma once
#include <string>
#include <vector>

namespace hf {

struct SampleInfo {
    float lengthSec = 0, rms = 0, peak = 0;
    float brightness = 0.5f;   // 0..1, from zero-crossing rate
    float decaySec = 0;        // time from peak to <10% of peak
    bool percussive = false;
};

struct SampleData {
    std::vector<float> data;   // mono copy; the original file is never touched
    float sr = 44100.f;
    SampleInfo info;
    std::string name;
};

SampleInfo analyzeSample(const float* d, int n, float sr);

} // namespace hf
