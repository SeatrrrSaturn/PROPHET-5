// Prophet-5 engine offline bench / demo renderer
#include "../Source/Dsp/P5Engine.h"
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <vector>
#include <chrono>
#include <string>
#include <filesystem>
#include <algorithm>

using namespace p5;

static void writeWav (const char* path, const std::vector<float>& l, const std::vector<float>& r, double sr)
{
    std::filesystem::create_directories (std::filesystem::path (path).parent_path());
    FILE* f = fopen (path, "wb");
    if (! f) { printf ("cannot write %s\n", path); return; }
    const uint32_t n = (uint32_t) l.size();
    const uint32_t dataBytes = n * 4;
    const uint32_t riff = dataBytes + 36;
    const uint32_t fmt = 16, rate = (uint32_t) sr, byteRate = (uint32_t) sr * 4;
    const uint16_t pcm = 1, ch = 2, align = 4, bps = 16;
    fwrite ("RIFF", 1, 4, f); fwrite (&riff, 4, 1, f); fwrite ("WAVEfmt ", 1, 8, f);
    fwrite (&fmt, 4, 1, f); fwrite (&pcm, 2, 1, f); fwrite (&ch, 2, 1, f);
    fwrite (&rate, 4, 1, f); fwrite (&byteRate, 4, 1, f); fwrite (&align, 2, 1, f); fwrite (&bps, 2, 1, f);
    fwrite ("data", 1, 4, f); fwrite (&dataBytes, 4, 1, f);
    std::vector<int16_t> buf (n * 2);
    for (uint32_t i = 0; i < n; ++i)
    {
        const float a = std::min (1.0f, std::max (-1.0f, l[i]));
        const float b = std::min (1.0f, std::max (-1.0f, r[i]));
        buf[2 * i] = (int16_t) std::lround (a * 32767.0f);
        buf[2 * i + 1] = (int16_t) std::lround (b * 32767.0f);
    }
    fwrite (buf.data(), 2, buf.size(), f);
    fclose (f);
}

struct Ev { double t; int type; int note; };

static void render (const Params& p, const std::vector<Ev>& evs, double seconds, const char* wavPath, double sr = 48000.0)
{
    Engine e;
    e.prepare (sr);
    e.setParams (p);
    const int n = (int) (seconds * sr);
    std::vector<float> L ((size_t) n), R ((size_t) n);
    std::vector<Ev> sorted = evs;
    std::sort (sorted.begin(), sorted.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; });
    size_t ei = 0;
    const int block = 64;
    for (int pos = 0; pos < n; )
    {
        const double t = pos / sr;
        while (ei < sorted.size() && sorted[ei].t <= t)
        {
            if (sorted[ei].type == 0) e.noteOn (sorted[ei].note);
            else e.noteOff (sorted[ei].note);
            ++ei;
        }
        const int m = std::min (block, n - pos);
        e.process (L.data() + pos, R.data() + pos, m);
        pos += m;
    }
    if (wavPath)
    {
        writeWav (wavPath, L, R, sr);
        double peak = 0, sq = 0;
        for (int i = 0; i < n; ++i) { peak = std::max (peak, (double) std::fabs (L[i])); sq += (double) L[i] * L[i]; }
        printf ("%-42s peak %.3f  rms %.4f\n", wavPath, peak, std::sqrt (sq / std::max (1, n)));
    }
}

static int countZeroCross (const std::vector<float>& x, int from, int to)
{
    int c = 0;
    for (int i = from + 1; i < to; ++i)
        if (x[i - 1] <= 0.0f && x[i] > 0.0f) ++c;
    return c;
}

int main (int argc, char** argv)
{
    setvbuf (stdout, nullptr, _IONBF, 0);
    printf ("p5_tests start\n");
    const double sr = 48000.0;
    const Patch* patches = factoryPatches();
    const int np = numFactoryPatches();
    printf ("factory patches: %d\n", np);

    // ---------- tuning test (A4 = 440) ----------
    {
        Params p;
        p.mixA = 0.9f; p.mixB = 0.0f; p.oscASaw = true; p.oscAFreq = 0.0f; p.oscAFine = 0.0f;
        p.cutoff = 0.9f; p.resonance = 0.0f; p.filterEnv = 0.0f; p.filterKbd = false;
        p.fA = 0.0f; p.fD = 0.0f; p.fS = 1.0f; p.fR = 0.05f;
        p.aA = 0.0f; p.aD = 0.0f; p.aS = 1.0f; p.aR = 0.05f;
        p.volume = 0.72f;
        Engine e; e.prepare (sr); e.setParams (p);
        e.noteOn (69);
        std::vector<float> L (96000), R (96000);
        for (int i = 0; i < 96000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        const int zc = countZeroCross (L, 24000, 72000);
        double peak = 0, sq = 0;
        for (int i = 48000; i < 96000; ++i) { peak = std::max (peak, (double) std::fabs (L[i])); sq += (double) L[i] * L[i]; }
        printf ("tuning A4: ~%.2f Hz (expect 440.0), peak %.3f rms %.4f\n", zc / 1.0, peak, std::sqrt (sq / 48000));
        // A-440 switch and master tune check
        p.a440 = false; p.masterTune = 50.0f; // +50 cents
        Engine e2; e2.prepare (sr); e2.setParams (p); e2.noteOn (69);
        for (int i = 0; i < 96000; i += 64) e2.process (L.data() + i, R.data() + i, 64);
        printf ("master tune +50c: ~%.2f Hz (expect 452.9)\n", countZeroCross (L, 24000, 72000) / 1.0);
        p.a440 = true;
        Engine e3; e3.prepare (sr); e3.setParams (p); e3.noteOn (69);
        for (int i = 0; i < 96000; i += 64) e3.process (L.data() + i, R.data() + i, 64);
        printf ("A-440 lock:       ~%.2f Hz (expect 440.0)\n", countZeroCross (L, 24000, 72000) / 1.0);
    }

    // ---------- resonance sweep ----------
    for (float res : { 0.0f, 0.3f, 0.6f, 0.85f, 0.95f, 1.0f })
    {
        Params p;
        p.cutoff = 0.5f; p.resonance = res; p.filterEnv = 0.0f; p.filterKbd = false;
        p.fA = 0.0f; p.fD = 0.0f; p.fS = 1.0f; p.fR = 0.05f;
        p.aA = 0.0f; p.aD = 0.0f; p.aS = 1.0f; p.aR = 0.05f;
        p.mixA = 0.85f; p.mixB = 0.0f;
        Engine e; e.prepare (sr); e.setParams (p); e.noteOn (48);
        std::vector<float> L (96000), R (96000);
        for (int i = 0; i < 96000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        double sq = 0, peak = 0;
        for (int i = 48000; i < 96000; ++i) { sq += (double) L[i] * L[i]; peak = std::max (peak, (double) std::fabs (L[i])); }
        printf ("res %.2f : rms %.4f peak %.3f\n", res, std::sqrt (sq / 48000), peak);
    }

    // ---------- self-oscillation: low-frequency Osc B only, high resonance ----------
    for (float res : { 0.90f, 0.96f, 1.0f })
    {
        Params p;
        p.cutoff = 0.42f; p.resonance = res; p.filterEnv = 0.0f; p.filterKbd = false;
        p.mixA = 0.0f; p.mixB = 0.7f; p.oscBSaw = false; p.oscBTri = false; p.oscBPulse = false; // silent osc, noise floor
        p.mixNoise = 0.0f;
        p.fA = 0.0f; p.fD = 0.0f; p.fS = 1.0f; p.fR = 0.05f;
        p.aA = 0.0f; p.aD = 0.0f; p.aS = 1.0f; p.aR = 0.05f;
        Engine e; e.prepare (sr); e.setParams (p); e.noteOn (48);
        std::vector<float> L (144000), R (144000);
        for (int i = 0; i < 144000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        const int zc = countZeroCross (L, 96000, 134400);
        double sq = 0, peak = 0;
        for (int i = 96000; i < 144000; ++i) { sq += (double) L[i] * L[i]; peak = std::max (peak, (double) std::fabs (L[i])); }
        printf ("self-osc res %.2f : approx %.0f Hz  rms %.4f peak %.3f\n", res, zc / 0.8, std::sqrt (sq / 48000), peak);
    }

    // ---------- 5-voice polyphony + voice stealing ----------
    {
        Params p = patches[0].p;
        Engine e; e.prepare (sr); e.setParams (p);
        for (int n : { 48, 52, 55, 59, 60, 64, 67 }) e.noteOn (n);
        std::vector<float> L (48000), R (48000);
        for (int i = 0; i < 48000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        int activeLeds = 0;
        for (int v = 0; v < kNumVoices; ++v) if (e.voiceLed (v) > 0.05f) ++activeLeds;
        double peak = 0; for (float v : L) peak = std::max (peak, (double) std::fabs (v));
        printf ("7-note steal test: active voice LEDs %d/5, peak %.3f\n", activeLeds, peak);
    }

    // ---------- unison + glide ----------
    {
        Params p = patches[4].p; // FAT UNISON
        p.glide = 0.12f;
        Engine e; e.prepare (sr); e.setParams (p);
        e.noteOn (48);
        std::vector<float> L (96000), R (96000);
        for (int i = 0; i < 40000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        e.noteOn (55);
        for (int i = 40000; i < 96000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        int active = 0; for (int v = 0; v < kNumVoices; ++v) if (e.voiceLed (v) > 0.05f) ++active;
        double peak = 0; for (int i = 40000; i < 96000; ++i) peak = std::max (peak, (double) std::fabs (L[i]));
        printf ("unison+glide test: active voices %d/5, peak %.3f\n", active, peak);
    }

    // ---------- benchmark ----------
    {
        Params p = patches[0].p;
        Engine e; e.prepare (sr); e.setParams (p);
        for (int n : { 48, 52, 55, 59, 60 }) e.noteOn (n);
        std::vector<float> L ((size_t) sr * 5), R ((size_t) sr * 5);
        auto t0 = std::chrono::high_resolution_clock::now();
        for (size_t i = 0; i < L.size(); i += 64) e.process (L.data() + i, R.data() + i, 64);
        auto t1 = std::chrono::high_resolution_clock::now();
        const double sec = std::chrono::duration<double> (t1 - t0).count();
        printf ("benchmark 5 voices 5.0s audio in %.3fs => %.2fx realtime\n", sec, 5.0 / sec);
    }

    // ---------- every factory patch should speak ----------
    {
        int quiet = 0;
        for (int i = 0; i < np; ++i)
        {
            Engine e; e.prepare (sr); e.setParams (patches[i].p);
            e.noteOn (48); e.noteOn (60);
            std::vector<float> L (sr * 2 > 90000 ? 90000 : 90000), R (90000);
            for (int pos = 0; pos < 90000; pos += 64) { const int m = std::min (64, 90000 - pos); e.process (L.data() + pos, R.data() + pos, m); }
            double sq = 0, peak = 0;
            for (float v : L) { sq += (double) v * v; peak = std::max (peak, (double) std::fabs (v)); }
            const double rms = std::sqrt (sq / L.size());
            if (rms < 0.004 || peak > 1.001) { ++quiet; printf ("  patch %2d %-16s rms %.4f peak %.3f\n", i + 1, patches[i].name, rms, peak); }
        }
        printf ("40-patch level check: %d issues\n", quiet);
    }

    // ---------- demo renders ----------
    std::string out = argc > 1 ? argv[1] : "D:/work/prophet/build/out/";
    if (out.back() != '/' && out.back() != '\\') out += '/';
    auto path = [&](const char* name) { return out + name; };

    {
        std::vector<Ev> ev;
        for (int n : { 48, 55, 60, 64 }) ev.push_back ({ 0.05, 0, n });
        for (int n : { 48, 55, 60, 64 }) ev.push_back ({ 1.6, 1, n });
        ev.push_back ({ 1.8, 0, 53 }); ev.push_back ({ 1.8, 0, 57 }); ev.push_back ({ 1.8, 0, 60 }); ev.push_back ({ 1.8, 0, 65 });
        render (patches[0].p, ev, 3.4, path ("p5_demo_brass.wav").c_str(), sr);
    }
    {
        std::vector<Ev> ev;
        for (int n : { 45, 52, 57, 60, 64 }) ev.push_back ({ 0.05, 0, n });
        for (int n : { 45, 52, 57, 60, 64 }) ev.push_back ({ 3.0, 1, n });
        render (patches[5].p, ev, 4.6, path ("p5_demo_pad.wav").c_str(), sr);
    }
    {
        std::vector<Ev> ev;
        int notes[] = { 60, 67, 64, 72, 67, 60 };
        double t = 0.1;
        for (int n : notes) { ev.push_back ({ t, 0, n }); ev.push_back ({ t + 0.28, 1, n }); t += 0.34; }
        render (patches[16].p, ev, 2.6, path ("p5_demo_sync.wav").c_str(), sr);
    }
    {
        std::vector<Ev> ev;
        int notes[] = { 36, 36, 43, 36, 48, 43, 36, 41 };
        double t = 0.05;
        for (int n : notes) { ev.push_back ({ t, 0, n }); ev.push_back ({ t + 0.22, 1, n }); t += 0.27; }
        render (patches[8].p, ev, 2.8, path ("p5_demo_bass.wav").c_str(), sr);
    }
    {
        std::vector<Ev> ev;
        int notes[] = { 48, 55, 60, 63, 67, 60, 55, 48 };
        double t = 0.05;
        for (int n : notes) { ev.push_back ({ t, 0, n }); ev.push_back ({ t + 0.28, 1, n }); t += 0.31; }
        render (patches[4].p, ev, 3.0, path ("p5_demo_unison.wav").c_str(), sr);
    }
    {
        std::vector<Ev> ev;
        int notes[] = { 60, 64, 67, 72, 67, 64, 60 };
        double t = 0.05;
        for (int n : notes) { ev.push_back ({ t, 0, n }); ev.push_back ({ t + 0.5, 1, n }); t += 0.55; }
        render (patches[24].p, ev, 4.4, path ("p5_demo_bells.wav").c_str(), sr);
    }
    return 0;
}