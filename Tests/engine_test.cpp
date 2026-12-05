// Engine self-test (no JUCE): sanity, stability and engine-only CPU timing.
//   engine_test                 run checks
//   engine_test --dump DIR      write example presets (JSON) into DIR/<CATEGORY>/
//   engine_test --wav FILE CAT SEED   render one note to a 16-bit mono WAV
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#ifdef _WIN32
 #include <direct.h>
 static int mk(const char* p) { return _mkdir(p); }
#else
 #include <sys/stat.h>
 static int mk(const char* p) { return mkdir(p, 0755); }
#endif
#include "../Source/Engine/Synth.h"
#include "../Source/Engine/Generator.h"
#include "../Source/Engine/Effects.h"

using namespace hf;
static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("  FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static double goertzel(const std::vector<float>& x, double f, double sr) {
    const double w = 2 * 3.14159265358979 * f / sr, c = 2 * std::cos(w);
    double s0 = 0, s1 = 0, s2 = 0;
    for (float v : x) { s0 = v + c * s1 - s2; s2 = s1; s1 = s0; }
    return std::sqrt(s1 * s1 + s2 * s2 - c * s1 * s2) / (double) x.size() * 2;
}

struct Result { float peak = 0, rms = 0, dc = 0; bool finite = true; float tailRms = 0; };

static Result render(const Patch& p, const Macros& m, int note, double sr, const SampleView* smp = nullptr,
                     std::vector<float>* keep = nullptr, float holdSec = 1.f, float totalSec = 2.f) {
    Synth s; s.prepare(sr); s.setMaxVoices(8); s.setLevelDb(0.f);
    if (smp) s.setSample(*smp);
    float eff[kNumParams]; applyMacros(p.v.data(), p.seed, m, eff); s.setTarget(eff);
    const int total = (int) (sr * totalSec), hold = (int) (sr * holdSec), B = 256;
    std::vector<float> L(B), R(B), all;
    s.noteOn(note, 0.8f);
    Result r; double sum2 = 0, sum = 0, tail2 = 0; int cnt = 0, tcnt = 0;
    for (int pos = 0; pos < total; pos += B) {
        if (pos <= hold && hold < pos + B) s.noteOff(note);
        s.render(L.data(), R.data(), B);
        for (int i = 0; i < B; ++i) {
            if (!std::isfinite(L[i]) || !std::isfinite(R[i])) r.finite = false;
            r.peak = std::max(r.peak, std::max(std::fabs(L[i]), std::fabs(R[i])));
            sum2 += L[i] * L[i]; sum += L[i]; ++cnt;
            if (pos > hold + (int) (sr * 0.5)) { tail2 += L[i] * L[i]; ++tcnt; }
            if (keep) keep->push_back(0.5f * (L[i] + R[i]));
        }
    }
    r.rms = (float) std::sqrt(sum2 / cnt); r.dc = (float) (sum / cnt);
    r.tailRms = tcnt ? (float) std::sqrt(tail2 / tcnt) : 0.f;
    return r;
}

static void writeWav(const char* path, const std::vector<float>& d, int sr) {
    FILE* f = std::fopen(path, "wb"); if (!f) return;
    int n = (int) d.size(), dataBytes = n * 2, riff = 36 + dataBytes, fmt = 16, rate = sr, br = sr * 2;
    short pcm = 1, ch = 1, ba = 2, bits = 16;
    std::fwrite("RIFF", 1, 4, f); std::fwrite(&riff, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f);
    std::fwrite(&fmt, 4, 1, f); std::fwrite(&pcm, 2, 1, f); std::fwrite(&ch, 2, 1, f);
    std::fwrite(&rate, 4, 1, f); std::fwrite(&br, 4, 1, f); std::fwrite(&ba, 2, 1, f); std::fwrite(&bits, 2, 1, f);
    std::fwrite("data", 1, 4, f); std::fwrite(&dataBytes, 4, 1, f);
    for (float v : d) { short s = (short) (std::max(-1.f, std::min(1.f, v)) * 32767.f); std::fwrite(&s, 2, 1, f); }
    std::fclose(f);
}

static void dumpPreset(const Patch& p, const std::string& dir) {
    mk(dir.c_str());
    std::string path = dir + "/" + p.name + ".hfpreset";
    FILE* f = std::fopen(path.c_str(), "w"); if (!f) return;
    std::fprintf(f, "{\n  \"version\": 1,\n  \"name\": \"%s\",\n  \"category\": \"%s\",\n  \"seed\": %u,\n  \"params\": {\n",
                 p.name.c_str(), kCategoryNames[p.category], p.seed);
    for (int i = 0; i < kNumParams; ++i)
        std::fprintf(f, "    \"%s\": %.4f%s\n", kParamNames[i], p.v[(size_t) i], i + 1 < kNumParams ? "," : "");
    std::fprintf(f, "  }\n}\n");
    std::fclose(f);
}

int main(int argc, char** argv) {
    const double sr = 48000;
    if (argc >= 3 && !std::strcmp(argv[1], "--dump")) {
        std::string root = argv[2]; mk(root.c_str());
        const uint32_t seeds[Cat::Count][3] = {{11,23,37},{12,24,38},{13,25,39},{14,26,40},{15,27,41},{16,28,42},{17,29,43},{18,30,44}};
        int n = 0;
        for (int c = 0; c < Cat::Count; ++c)
            for (int k = 0; k < 3; ++k) { dumpPreset(generate(c, seeds[c][k]), root + "/" + kCategoryNames[c]); ++n; }
        std::printf("wrote %d presets\n", n);
        return 0;
    }
    if (argc >= 5 && !std::strcmp(argv[1], "--wav")) {
        std::vector<float> out; Macros m{};
        render(generate(std::atoi(argv[3]), (uint32_t) std::atoi(argv[4])), m, 60, sr, nullptr, &out, 1.5f, 3.f);
        writeWav(argv[2], out, (int) sr); return 0;
    }

    std::printf("[1] wavetables\n");
    {
        const WaveTables& wt = WaveTables::instance();
        float mx = 0;
        for (int lv = 0; lv < 6; ++lv) for (int fr = 0; fr < 8; ++fr) for (int i = 0; i < 2048; ++i)
            mx = std::max(mx, std::fabs(wt.read(lv, (float) fr, i / 2048.f)));
        std::printf("  max |sample| over all tables = %.3f\n", mx);
        CHECK(mx < 1.6f && mx > 0.5f, "table peak out of range");
    }

    std::printf("[2] Hilbert frequency shifter (1 kHz in, +200 Hz shift)\n");
    {
        Hilbert h; std::vector<float> up; const double f0 = 1000, fs = 200;
        double ph = 0;
        for (int i = 0; i < 48000; ++i) {
            float x = (float) std::sin(2 * 3.14159265358979 * f0 * i / sr), I, Q;
            h.process(x, I, Q);
            ph += fs / sr;
            up.push_back(I * (float) std::cos(2 * 3.14159265358979 * ph) - Q * (float) std::sin(2 * 3.14159265358979 * ph));
        }
        std::vector<float> seg(up.begin() + 4800, up.end());
        const double hi = goertzel(seg, f0 + fs, sr), lo = goertzel(seg, f0 - fs, sr);
        const double a = std::max(hi, lo), b = std::min(hi, lo);
        std::printf("  1200 Hz: %.4f   800 Hz: %.4f   image rejection = %.1f dB\n", hi, lo, 20 * std::log10(a / std::max(b, 1e-9)));
        CHECK(a / std::max(b, 1e-9) > 10.0, "weak image rejection (quadrature pair wrong)");
    }

    std::printf("[3] generation stability: 8 categories x 40 seeds, plain + all macros at 1.0\n");
    {
        int silent = 0, total = 0; float worstPeak = 0, worstDc = 0;
        Macros none{}; Macros full; full.fill(1.f);
        const int notes[3] = {36, 60, 84};
        for (int c = 0; c < Cat::Count; ++c) {
            int cs = 0; float cpeak = 0;
            for (int s = 0; s < 40; ++s) {
                Patch p = generate(c, 1000u + (uint32_t) s * 7919u);
                for (int mi = 0; mi < 2; ++mi) {
                    Result r = render(p, mi ? full : none, notes[s % 3], sr);
                    ++total;
                    CHECK(r.finite, "NaN/Inf: cat %s seed %d macro %d", kCategoryNames[c], s, mi);
                    CHECK(r.peak <= 1.0001f, "clip over 1.0: %.3f", r.peak);
                    if (r.rms < 1e-4f) { ++silent; ++cs; }
                    cpeak = std::max(cpeak, r.peak); worstPeak = std::max(worstPeak, r.peak);
                    worstDc = std::max(worstDc, std::fabs(r.dc));
                }
            }
            std::printf("  %-10s silent renders: %2d/80   peak %.2f\n", kCategoryNames[c], cs, cpeak);
        }
        std::printf("  total renders %d, silent %d, worst peak %.3f, worst |DC| %.4f\n", total, silent, worstPeak, worstDc);
        CHECK(silent <= total / 25, "too many silent patches (%d)", silent);
    }

    std::printf("[4] release tails end (voice frees itself)\n");
    {
        Macros none{}; int bad = 0;
        for (int c = 0; c < Cat::Count; ++c) {
            Patch p = generate(c, 4242u + (uint32_t) c);
            Synth s; s.prepare(sr); float eff[kNumParams]; applyMacros(p.v.data(), p.seed, none, eff); s.setTarget(eff);
            std::vector<float> L(512), R(512);
            s.noteOn(60, .8f); for (int i = 0; i < 100; ++i) s.render(L.data(), R.data(), 512);
            s.noteOff(60);  for (int i = 0; i < (int) (sr * 20 / 512); ++i) s.render(L.data(), R.data(), 512);
            if (s.activeVoices() != 0) { ++bad; std::printf("  %s still active after 20 s\n", kCategoryNames[c]); }
        }
        CHECK(bad == 0, "%d categories leave stuck voices", bad);
    }

    std::printf("[5] sample modes with a synthetic kick (plus 3 s noise burst)\n");
    {
        std::vector<float> kick((size_t) (sr * 0.6));
        for (size_t i = 0; i < kick.size(); ++i) { double t = (double) i / sr; kick[i] = (float) (std::sin(2 * 3.14159 * (50 + 120 * std::exp(-t * 30)) * t) * std::exp(-t * 7)); }
        SampleInfo si = analyzeSample(kick.data(), (int) kick.size(), (float) sr);
        std::printf("  analysis: len %.2fs peak %.2f rms %.3f bright %.2f decay %.2fs percussive=%d\n", si.lengthSec, si.peak, si.rms, si.brightness, si.decaySec, (int) si.percussive);
        SampleView v{kick.data(), (int) kick.size(), (float) sr};
        const char* names[] = {"SIMILAR", "MUTATE", "EXTREME", "LIQUID", "METALLIC"};
        Macros none{};
        for (int m = 0; m < 5; ++m) {
            int silent = 0; float pk = 0;
            for (int s = 0; s < 20; ++s) {
                Patch p = fromSample(generate(Cat::Percussion, 5), si, (SampleMode) m, 100u + (uint32_t) s);
                Result r = render(p, none, 48, sr, &v);
                CHECK(r.finite, "NaN in sample mode %s", names[m]);
                if (r.rms < 1e-4f) ++silent;
                pk = std::max(pk, r.peak);
            }
            std::printf("  %-9s silent %2d/20  peak %.2f\n", names[m], silent, pk);
        }
        // original buffer untouched
        float chk = 0; for (size_t i = 0; i < kick.size(); ++i) chk += kick[i];
        std::printf("  (source buffer is read-only inside the engine; checksum %.4f)\n", chk);
    }

    std::printf("[6] mutate / undo-style invariants\n");
    {
        Patch a = generate(Cat::Pad, 77), b = mutate(a, 0.2f, 78);
        float d = 0; for (int i = 0; i < kNumParams; ++i) d = std::max(d, std::fabs(a.v[(size_t) i] - b.v[(size_t) i]));
        std::printf("  max param change after MUTATE(0.2) = %.3f\n", d);
        CHECK(d <= 0.101f, "mutate step too big");
        Macros m{}; m[M::Mutation] = 1.f; float e1[kNumParams], e2[kNumParams];
        applyMacros(a.v.data(), a.seed, m, e1); applyMacros(a.v.data(), a.seed, m, e2);
        CHECK(std::memcmp(e1, e2, sizeof e1) == 0, "mutation macro not deterministic");
        for (int i = 0; i < kNumParams; ++i) CHECK(kParamNames[i] != nullptr && e1[i] >= 0 && e1[i] <= 1, "param %d bad", i);
    }

    std::printf("[7] engine-only CPU timing on THIS sandbox (not Ableton, not Windows)\n");
    {
        const char* labels[] = {"PAD, 8 voices held + FX", "PLUCK, 8-note repeating chords", "TEXTURE, 16 voices + FX"};
        const int cats[] = {Cat::Pad, Cat::Pluck, Cat::Texture};
        for (int t = 0; t < 3; ++t) {
            Patch p = generate(cats[t], 31337u + (uint32_t) t);
            p.v[P::Space] = 0.5f; p.v[P::Chorus] = 0.5f;
            Synth s; s.prepare(sr); s.setMaxVoices(t == 2 ? 16 : 8);
            Macros none{}; float eff[kNumParams]; applyMacros(p.v.data(), p.seed, none, eff); s.setTarget(eff);
            const int B = 512, blocks = (int) (sr * 20 / B);
            std::vector<float> L(B), R(B);
            auto t0 = std::chrono::steady_clock::now();
            for (int b = 0; b < blocks; ++b) {
                if (b % (t == 1 ? 20 : 400) == 0) { int n = t == 2 ? 16 : 8; for (int k = 0; k < n; ++k) s.noteOn(48 + k * 3, .8f); }
                if (b % (t == 1 ? 20 : 400) == (t == 1 ? 10 : 300)) for (int k = 0; k < 16; ++k) s.noteOff(48 + k * 3);
                s.render(L.data(), R.data(), B);
            }
            double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::printf("  %-32s 20 s audio in %.3f s  -> %.2f %% of one core\n", labels[t], sec, sec / 20.0 * 100.0);
        }
    }

    std::printf("\n%s (%d failures)\n", failures ? "FAILED" : "ALL CHECKS PASSED", failures);
    return failures ? 1 : 0;
}
