// The engine by itself: tuning, loudness, touch, silence after a note, folding, clicks and cost.
#include "Sky.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#if defined(__SSE__)
 #include <xmmintrin.h>
#endif
using namespace synthorium;
static int fails = 0;
#define CHECK(c, ...) do { if (! (c)) { std::printf ("FAIL: "); std::printf (__VA_ARGS__); std::printf ("\n"); ++fails; } } while (0)
struct Rig
{
    std::unique_ptr<Sky> sky = std::make_unique<Sky>(); Settings s; double fs; int a, b; std::vector<float> l, r;
    Rig (int first, double rate = 48000, int second = 0) : fs (rate), a (first), b (second) { s.room = s.chorus = 0; s.warmth = 0; s.life = 0; sky->prepare (rate); }
    void on (int k, float t) { sky->noteOn (k, t, a, b, s); }
    void run (double sec, int block = 256) { for (int left = (int) (sec * fs); left > 0; left -= block) { const int n = std::min (block, left); const auto at = l.size(); l.resize (at + (size_t) n); r.resize (at + (size_t) n); sky->render (&l[at], &r[at], n, s); } }
    double level (size_t x, size_t y) const { double e = 0; for (size_t i = x; i < y; ++i) e += l[i] * l[i] + r[i] * r[i]; return std::sqrt (e / 2 / (double) (y - x)); }
    double loudest() const { double m = 0; const auto w = (size_t) (0.3 * fs); for (size_t i = 0; i + w <= l.size(); i += w / 3) m = std::max (m, level (i, i + w)); return 20 * std::log10 (m + 1e-12); }
};
static double tone (const std::vector<float>& x, size_t a, size_t n, double hz, double fs) { double c = 0, s = 0; for (size_t i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * pi * (double) i / (double) n), p = 2 * pi * hz * (double) i / fs; c += w * x[a + i] * std::cos (p); s += w * x[a + i] * std::sin (p); } return 4 * std::sqrt (c * c + s * s) / (double) n; }

int main (int argc, char**)
{
#if defined(__SSE__)
    _mm_setcsr (_mm_getcsr() | 0x8040);
#endif
    const int count = (int) voices().size(); std::string trims;
    for (int v = 0; v < count; ++v)
    {
        const auto& q = voices()[(size_t) v]; double loud = 0; CHECK (q.oscs.size() <= maxOscs, "%s has too many oscillators", q.name);
        for (size_t i = 0; i < q.oscs.size(); ++i) if (const int to = q.oscs[i].into; to >= 0) CHECK (to > (int) i && to < (int) q.oscs.size(), "%s: oscillator %d bends one that is not there", q.name, (int) i);
        for (int k : { 45, 57, 69 }) { Rig g (v); g.on (k, 0.8f); g.run (2.5); loud += g.loudest() / 3; }
        double soft, hard; { Rig g (v); g.on (60, 0.25f); g.run (2.5); soft = g.loudest(); } { Rig g (v); g.on (60, 1); g.run (2.5); hard = g.loudest(); }
        std::printf ("%-18s %6.1f dB, %5.1f dB from soft to hard, %d oscillators\n", q.name, loud, hard - soft, (int) q.oscs.size()); char t[32]; std::snprintf (t, 32, "%.1ff, ", q.trim - 21 - loud); trims += t;
        CHECK (std::abs (loud + 21) < 1, "%s is not as loud as the others", q.name); CHECK (hard - soft > 6, "%s hardly answers to touch", q.name);
        for (double rate : { 44100.0, 96000.0 }) for (int k : { 24, 60, 100 }) { Rig g (v, rate); g.on (k, 1); g.run (0.6); float top = 0; for (float x : g.l) { CHECK (std::isfinite (x), "not a number"); top = std::max (top, std::abs (x)); } CHECK (top < 0.99f && top > 0.0005f, "%s key %d peak %.4f", q.name, k, top); }
        { Rig g (v); g.on (60, 0.9f); g.run (0.6); g.sky->noteOff (60); g.run (7); CHECK (g.sky->sounding() == 0, "%s rings on", q.name); g.sky->setPedal (true); g.on (60, 0.9f); g.sky->noteOff (60); g.run (0.3); CHECK (g.sky->sounding() == 1, "%s: the pedal holds", q.name); g.sky->setPedal (false); g.run (7); CHECK (g.sky->sounding() == 0, "%s: the pedal lets go", q.name); }
        {   // folding: at twice the rate, a high note must hold the same partials below 18 kHz
            Rig g (v), h (v, 96000); g.on (94, 1); h.on (94, 1); g.run (0.5); h.run (0.5); double ref = 0, worst = 0, where = 0; for (double f = 100; f < 17000; f += 24) { const double x = tone (g.l, 9600, 4800, f, 48000), y = tone (h.l, 19200, 9600, f, 96000); ref = std::max (ref, y); if (x - y > worst) { worst = x - y; where = f; } }
            CHECK (worst < ref * 0.02, "%s folds: %.0f dB at %.0f Hz", q.name, 20 * std::log10 (worst / ref), where); }
    }
    std::printf ("trims: %s\n", trims.c_str());
    {   // in tune
        int flute = 0; for (int i = 0; i < count; ++i) if (std::string (voices()[(size_t) i].name) == "Licorice Stick") flute = i;
        for (double rate : { 44100.0, 48000.0, 96000.0 }) for (int k : { 33, 60, 84 }) { Rig g (flute, rate); g.on (k, 0.7f); g.run (1.5); double best = 0, at = 0; for (double c = -5; c <= 5; ++c) { const double x = tone (g.l, (size_t) (0.4 * rate), (size_t) rate, keyHz (k) * std::exp2 (c / 1200), rate); if (x > best) { best = x; at = c; } } CHECK (std::abs (at) <= 1, "key %d at %.0f: %.0f cents off", k, rate, at); }
        Rig g (flute); g.s.life = 1; double a[2]; for (auto& x : a) { g.on (60, 0.7f); g.run (0.5); x = g.l[g.l.size() - 9000]; g.sky->noteOff (60); g.run (1); } CHECK (std::abs (a[0] - a[1]) > 1e-5, "no two notes are the same");
    }
    {   // clicks: fast playing, stolen notes and changing knobs
        Rig g (0, 48000, 11); g.s.mode = together; g.s.life = 0.5f; g.s.chorus = 0.5f; g.s.room = 0.4f; for (int i = 0; i < 90; ++i) { g.on (36 + (i * 7) % 24, 0.6f); if (i % 3 == 0) g.sky->noteOff (36 + ((i - 2) * 7) % 24); g.s.metal = (float) (i % 5) * 0.4f; g.run (0.06); }
        float jump = 0; for (size_t i = 1; i < g.l.size(); ++i) jump = std::max (jump, std::abs (g.l[i] - g.l[i - 1])); std::printf ("biggest step between two samples: %.3f\n", jump); CHECK (jump < 0.3f, "a click"); }
    {   // split and layers
        Rig g (4, 48000, 11); g.s.mode = split; g.on (48, 0.8f); g.run (1); CHECK (tone (g.l, 20000, 20000, keyHz (48), 48000) > 0.01, "the low side"); g.on (72, 0.8f); g.run (0.1); int lit = 0; for (auto& s : g.sky->stars) lit += s.level > 0; CHECK (lit >= 6, "the stars show both"); }
    { Rig g (11, 48000, 20); g.s.mode = together; g.s.life = 0.5f; g.s.chorus = g.s.room = g.s.warmth = 0.5f; for (int i = 0; i < 16; ++i) g.on (36 + 3 * i, 0.8f); g.l.reserve (500000); g.r.reserve (500000); const auto t = std::chrono::steady_clock::now(); g.run (8, 128); std::printf ("sixteen notes of two voices each: %.1f%% of one core\n", std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count() / 8 * 100); }
    { Rig g (0); g.s.room = g.s.chorus = g.s.warmth = 0.3f; const auto t = std::chrono::steady_clock::now(); g.run (8, 128); std::printf ("doing nothing: %.2f%% of one core\n", std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count() / 8 * 100); }
    std::printf (fails ? "%d FAILURES\n" : "All engine tests passed\n", fails); return fails && argc < 2 ? 1 : 0;
}
