#include "SampleData.h"
#include "Dsp.h"

namespace hf {

SampleInfo analyzeSample(const float* d, int n, float sr) {
    SampleInfo r;
    if (!d || n < 16) return r;
    r.lengthSec = (float) n / sr;
    double sum2 = 0;
    for (int i = 0; i < n; ++i) { sum2 += (double) d[i] * d[i]; r.peak = std::max(r.peak, std::fabs(d[i])); }
    r.rms = (float) std::sqrt(sum2 / n);

    const int zn = std::min(n, (int) (sr * 0.5f));
    int cross = 0;
    for (int i = 1; i < zn; ++i) if ((d[i - 1] < 0) != (d[i] < 0)) ++cross;
    const float zcrHz = (float) cross / (2.f * ((float) zn / sr));
    r.brightness = clamp01(std::log2(std::max(zcrHz, 50.f) / 50.f) / 7.f);

    const int win = std::max(1, (int) (sr * 0.01f));
    const int nw = n / win;
    float pk = 0; int pkw = 0;
    std::vector<float> env((size_t) nw);
    for (int w = 0; w < nw; ++w) {
        float m = 0;
        for (int i = 0; i < win; ++i) m = std::max(m, std::fabs(d[w * win + i]));
        env[(size_t) w] = m;
        if (m > pk) { pk = m; pkw = w; }
    }
    int endw = nw;
    for (int w = pkw; w < nw; ++w) if (env[(size_t) w] < 0.1f * pk) { endw = w; break; }
    r.decaySec = (float) (endw - pkw) * 0.01f;
    r.percussive = r.decaySec < 0.6f;
    return r;
}

} // namespace hf
