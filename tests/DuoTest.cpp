// The Solstice's engine by itself: tuning, folding, both filters, touch, pressure, silence, clicks and cost.
#include "Duo.h"
#include <chrono>
#include <cstdio>
#include <memory>
#if defined(__SSE__)
 #include <xmmintrin.h>
#endif
using namespace synthorium;
static int fails = 0;
#define CHECK(c, ...) do { if (! (c)) { std::printf ("FAIL: "); std::printf (__VA_ARGS__); std::printf ("\n"); ++fails; } } while (0)
struct Rig
{
    std::unique_ptr<Duo> e = std::make_unique<Duo>(); DuoSettings s; double fs; std::vector<float> l, r;
    explicit Rig (double rate = 48000) : fs (rate) { s.warmth = s.chorus = s.room = 0; s.life = s.touchBright = s.touchLoud = 0; s.mix = 0; for (auto& h : s.half) { h.low = 18000; h.hold = 1; } e->prepare (rate); }
    void run (double sec, int block = 128) { for (int left = (int) (sec * fs); left > 0; left -= block) { const int n = std::min (left, block); const auto at = l.size(); l.resize (at + (size_t) n); r.resize (at + (size_t) n); e->render (&l[at], &r[at], n, s); } }
    double level (double a, double b) const { double q = 0; for (auto i = (size_t) (a * fs); i < (size_t) (b * fs); ++i) q += l[i] * l[i]; return 10 * std::log10 (q / ((b - a) * fs) + 1e-20); }
};
static double tone (const std::vector<float>& x, size_t a, size_t n, double hz, double fs) { double c = 0, s = 0; for (size_t i = 0; i < n; ++i) { const double v = 2 * pi * (double) i / (double) n, w = 0.42 - 0.5 * std::cos (v) + 0.08 * std::cos (2 * v), p = 2 * pi * hz * (double) i / fs; c += w * x[a + i] * std::cos (p); s += w * x[a + i] * std::sin (p); } return 2 * std::sqrt (c * c + s * s) / 0.42 / (double) n; }
static double db (double v) { return 20 * std::log10 (v + 1e-12); }
int main()
{
#if defined(__SSE__)
    _mm_setcsr (_mm_getcsr() | 0x8040);
#endif
    for (double rate : { 44100.0, 48000.0, 96000.0 }) for (int half = 0; half < 2; ++half) for (int pure = 0; pure < 2; ++pure) { Rig g (rate); g.s.mix = (float) half; for (auto& h : g.s.half) { h.saw = 1 - (float) pure; h.sine = (float) pure; } g.e->noteOn (69, 0.8f, g.s); g.run (1.4); double best = 0, at = 0; for (double c = -5; c <= 5; ++c) { const double v = tone (g.l, (size_t) (0.3 * rate), (size_t) rate, 440 * std::exp2 (c / 1200), rate); if (v > best) { best = v; at = c; } } CHECK (std::abs (at) <= 1, "half %d is %.0f cents off", half + 1, at); if (pure) CHECK (db (tone (g.l, 24000, 12000, 1320, rate) / best) < -50, "the sine is pure"); }
    for (int kind = 0; kind < 2; ++kind) { Rig g; g.s.half[0].saw = kind == 0; g.s.half[0].square = kind == 1; g.s.half[0].width = 0.7f; g.e->noteOn (91, 0.8f, g.s); g.run (0.6); const double base = keyHz (91), top = tone (g.l, 9600, 9600, base, 48000); double worst = 0; for (double f = 60; f < 16000; f += 31) if (std::abs (f / base - std::round (f / base)) * base >= 35) worst = std::max (worst, tone (g.l, 9600, 9600, f, 48000)); std::printf ("folding: %.0f dB\n", db (worst / top)); CHECK (db (worst / top) < -55, "folds"); }
    { double y[2], z[2]; for (int o = 0; o < 2; ++o) { Rig g; g.s.half[0].low = 200; g.e->noteOn (60, 0.8f, g.s); g.run (0.6); y[o] = db (tone (g.l, 9600, 9600, keyHz (60) * (o ? 16 : 8), 48000)); Rig h; h.s.half[0].high = 4000; h.e->noteOn (60, 0.8f, h.s); h.run (0.6); z[o] = db (tone (h.l, 9600, 9600, keyHz (60) * (o ? 2 : 1), 48000)); } std::printf ("low pass %.1f dB and high pass %.1f dB an octave\n", y[0] - y[1] - 6, z[1] - z[0] + 6); CHECK (std::abs (y[0] - y[1] - 18) < 2 && std::abs (z[1] - z[0] - 6) < 2, "slopes"); }
    { Rig g; g.s.half[0].low = 300; g.s.half[0].start = 3; g.s.half[0].peak = 4; g.s.half[0].fRise = 0.4f; g.s.half[0].fFall = 0.4f; g.e->noteOn (48, 0.8f, g.s); g.run (1.6); auto high = [&] (double t) { return tone (g.l, (size_t) (t * 48000), 4800, keyHz (48) * 12, 48000); }; CHECK (high (0.35) > 4 * high (0.02) && high (0.35) > 4 * high (1.4), "the filter's envelope rises and falls back"); }
    { double soft, hard, pressed; { Rig g; g.s.touchLoud = g.s.touchBright = 1; g.s.half[0].low = 1000; g.e->noteOn (60, 0.2f, g.s); g.run (0.5); soft = g.level (0.2, 0.5); } { Rig g; g.s.touchLoud = g.s.touchBright = 1; g.s.half[0].low = 1000; g.e->noteOn (60, 1, g.s); g.run (0.5); hard = g.level (0.2, 0.5); } CHECK (hard > soft + 8, "touch");
      Rig g; g.s.pressBright = 1; g.s.half[0].low = 400; g.e->noteOn (48, 0.8f, g.s); g.e->noteOn (67, 0.8f, g.s); g.run (0.5); g.e->setKeyPressure (67, 1); g.run (0.7); pressed = db (tone (g.l, 43200, 9600, keyHz (67) * 5, 48000) / tone (g.l, 9600, 9600, keyHz (67) * 5, 48000)); const double other = db (tone (g.l, 43200, 9600, keyHz (48) * 7, 48000) / tone (g.l, 9600, 9600, keyHz (48) * 7, 48000)); std::printf ("pressing one key: %.1f dB more of it, %.1f dB of the other\n", pressed, other); CHECK (pressed > 6 && std::abs (other) < 1, "pressure belongs to one key"); }
    { Rig h; h.e->noteOn (60, 0.8f, h.s); h.run (0.3); h.e->noteOff (60, h.s); h.run (1.2); CHECK (h.e->sounding() == 0 && h.level (1.2, 1.5) < -100, "it stops"); h.e->setPedal (true); h.e->noteOn (60, 0.8f, h.s); h.e->noteOff (60, h.s); h.run (0.3); CHECK (h.e->sounding() == 1, "pedal"); h.e->setPedal (false); h.run (1.2); CHECK (h.e->sounding() == 0, "pedal lets go");
      for (int i = 0; i < 10; ++i) h.e->noteOn (40 + 5 * i, 0.8f, h.s); h.run (0.1); CHECK (h.e->sounding() == 8, "eight notes"); for (int i = 0; i < 10; ++i) h.e->noteOff (40 + 5 * i, h.s); h.run (1.2); CHECK (h.e->sounding() == 0, "all let go");
      h.s.unison = true; h.e->setPedal (true); h.e->noteOn (50, 0.8f, h.s); h.e->noteOff (50, h.s); h.run (0.2); CHECK (h.e->sounding() == 8, "stacked, with the pedal"); h.e->setPedal (false); h.run (1.2); CHECK (h.e->sounding() == 0, "stacked, and off"); }
    { Rig g; g.s.half[0].saw = 0; g.s.half[0].sine = 1; g.s.half[0].rise = 0.01f; g.s.ringDepth = 0.6f; g.s.ringSpeed = 90; for (int i = 0; i < 80; ++i) { g.e->noteOn (36 + (i * 7) % 30, 0.7f, g.s); if (i % 2) g.e->noteOff (36 + ((i - 1) * 7) % 30, g.s); g.run (0.05); } float j = 0, top = 0; for (size_t i = 1; i < g.l.size(); ++i) { j = std::max (j, std::abs (g.l[i] - g.l[i - 1])); top = std::max (top, std::abs (g.l[i])); } std::printf ("biggest step %.3f, peak %.2f\n", j, top); CHECK (j < 0.15f && top < 1, "a click"); }
    { Rig g; g.s.mix = 0.5f; for (auto& h : g.s.half) { h.square = h.sine = 0.6f; h.noise = 0.1f; h.high = 200; h.motion = 0.5f; } g.s.life = 0.5f; g.s.ringDepth = 0.3f; g.s.room = g.s.chorus = g.s.warmth = 0.4f; for (int i = 0; i < 8; ++i) g.e->noteOn (40 + 5 * i, 0.8f, g.s); g.l.reserve (500000); g.r.reserve (500000); const auto t = std::chrono::steady_clock::now(); g.run (8, 64); std::printf ("eight notes of both halves with everything on: %.1f%% of one core\n", std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count() / 8 * 100); for (float x : g.l) CHECK (std::isfinite (x), "not a number"); }
    std::printf (fails ? "%d FAILURES\n" : "All Solstice tests passed\n", fails); return fails ? 1 : 0;
}
