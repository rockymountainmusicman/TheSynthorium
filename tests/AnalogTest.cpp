// The analog engine by itself: tuning, folding, the filter, the envelope, the arpeggiator, silence, clicks and cost.
#include "Analog.h"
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
    std::unique_ptr<Analog> e = std::make_unique<Analog>(); AnalogSettings s; double fs; std::vector<float> l, r;
    explicit Rig (double rate = 48000) : fs (rate) { s.warmth = s.chorus = s.room = 0; s.life = 0; s.touch = 0; s.cutoff = 20000; s.envelope = 0; s.follow = 0; s.sustain = 1; e->prepare (rate); }
    void run (double sec, int block = 128) { for (int left = (int) (sec * fs); left > 0; left -= block) { const int n = std::min (left, block); const auto at = l.size(); l.resize (at + (size_t) n); r.resize (at + (size_t) n); e->render (&l[at], &r[at], n, s); if (s.playing) s.beat += n / fs * s.bpm / 60; } }
    double level (double a, double b) const { double q = 0; for (auto i = (size_t) (a * fs); i < (size_t) (b * fs); ++i) q += l[i] * l[i]; return 10 * std::log10 (q / ((b - a) * fs) + 1e-20); }
};
static double tone (const std::vector<float>& x, size_t a, size_t n, double hz, double fs) { double c = 0, s = 0; for (size_t i = 0; i < n; ++i) { const double v = 2 * pi * (double) i / (double) n, w = 0.42 - 0.5 * std::cos (v) + 0.08 * std::cos (2 * v), p = 2 * pi * hz * (double) i / fs; c += w * x[a + i] * std::cos (p); s += w * x[a + i] * std::sin (p); } return 2 * std::sqrt (c * c + s * s) / 0.42 / (double) n; }
int main()
{
#if defined(__SSE__)
    _mm_setcsr (_mm_getcsr() | 0x8040);
#endif
    for (double rate : { 44100.0, 48000.0, 96000.0 }) for (int k : { 33, 60, 84 }) { Rig g (rate); g.e->noteOn (k, 0.8f, g.s); g.run (1.4); double best = 0, at = 0; for (double c = -5; c <= 5; ++c) { const double v = tone (g.l, (size_t) (0.3 * rate), (size_t) rate, keyHz (k) * std::exp2 (c / 1200), rate); if (v > best) { best = v; at = c; } } CHECK (std::abs (at) <= 1, "key %d at %.0f is %.0f cents off", k, rate, at); }
    for (int kind = 0; kind < 3; ++kind)
    {   // folding on a high note: whatever is not a multiple of the lowest tone in it
        Rig g; g.s.mono = true; g.s.saw = kind == 0; g.s.pulse = kind == 1; g.s.width = 0.7f; g.s.sub = kind == 2; g.s.subShape = 1; g.e->noteOn (91, 0.8f, g.s); g.run (0.6); const double base = keyHz (91) / (kind == 2 ? 4 : 1), top = tone (g.l, 9600, 9600, base, 48000); double worst = 0, where = 0;
        for (double f = 60; f < 16000; f += 31) { if (std::abs (f / base - std::round (f / base)) * base < 35) continue; const double v = tone (g.l, 9600, 9600, f, 48000); if (v > worst) { worst = v; where = f; } } const double d = 20 * std::log10 (worst / top); std::printf ("folding of %s: %.0f dB at %.0f Hz\n", kind == 0 ? "saw" : kind == 1 ? "pulse" : "sub", d, where); CHECK (d < -55, "folds");
    }
    {   // the filter: 24 dB an octave, and at full resonance it sings by itself, in tune with its knob
        double y[3]; int i = 0; for (int k : { 48, 72, 84 }) { Rig g; g.s.saw = 0; g.s.sub = 0.05f; g.s.cutoff = 250; g.s.mono = true; g.e->noteOn (k + 12, 0.8f, g.s); g.run (0.6); y[i++] = 20 * std::log10 (tone (g.l, 9600, 9600, keyHz (k), 48000)); } std::printf ("one octave higher, the filter lets through %.1f dB less\n", y[1] - y[2]); CHECK (y[1] - y[2] > 19 && y[1] - y[2] < 26, "slope");
        for (double f : { 220.0, 880.0, 3520.0 }) { Rig g; g.s.saw = 0; g.s.noise = 0.02f; g.s.resonance = 1; g.s.cutoff = (float) f; g.e->noteOn (60, 0.8f, g.s); g.run (1.2); double best = 0, at = 0; for (double c = -120; c <= 120; c += 4) { const double v = tone (g.l, 24000, 24000, f * std::exp2 (c / 1200), 48000); if (v > best) { best = v; at = c; } } std::printf ("sings at %.0f cents from %.0f Hz, %.1f dB\n", at, f, g.level (0.5, 1.2)); CHECK (std::abs (at) < 60 && best > 0.02, "self oscillation"); }
    }
    {   // the envelope's times, silence, and the pedal
        Rig g; g.s.attack = 0.5f; g.s.decay = 1; g.s.sustain = 0; g.e->noteOn (48, 0.8f, g.s); g.run (2.5); CHECK (g.level (0.44, 0.54) > g.level (0.05, 0.1) + 6 && g.level (1.45, 1.55) < g.level (0.5, 0.6) - 25, "attack and decay");
        Rig h; h.e->noteOn (60, 0.8f, h.s); h.run (0.3); h.e->noteOff (60, h.s); h.run (0.8); CHECK (h.e->sounding() == 0 && h.level (0.8, 1.1) < -100, "it stops"); h.e->setPedal (true); h.e->noteOn (60, 0.8f, h.s); h.e->noteOff (60, h.s); h.run (0.3); CHECK (h.e->sounding() == 1, "pedal"); h.e->setPedal (false); h.run (1); CHECK (h.e->sounding() == 0, "pedal lets go");
        Rig m; m.s.mono = true; m.e->noteOn (48, 0.8f, m.s); m.run (0.1); m.e->noteOn (55, 0.8f, m.s); m.run (0.1); m.e->noteOff (55, m.s); m.run (0.5); CHECK (tone (m.l, 14400, 14400, keyHz (48), 48000) > 0.05, "back to the key that is still down"); m.e->noteOff (48, m.s); m.run (1); CHECK (m.e->sounding() == 0, "one-note synth stops");
        m.e->setPedal (true); m.e->noteOn (50, 0.8f, m.s); m.e->noteOff (50, m.s); m.run (0.3); CHECK (m.e->sounding() == 1, "pedal on one note"); m.e->setPedal (false); m.run (1); CHECK (m.e->sounding() == 0, "and off");
        Rig p; for (int i = 0; i < 9; ++i) p.e->noteOn (40 + 5 * i, 0.8f, p.s); p.run (0.2); CHECK (p.e->sounding() == 6, "six notes"); for (int i = 0; i < 9; ++i) p.e->noteOff (40 + 5 * i, p.s); p.run (1); CHECK (p.e->sounding() == 0, "all let go");
        Rig u; u.s.unison = true; u.e->noteOn (48, 0.8f, u.s); u.run (0.2); u.e->noteOff (48, u.s); u.run (1); CHECK (u.e->sounding() == 0, "unison stops");
    }
    {   // the arpeggiator in time with the song
        for (int block : { 64, 441 }) { Rig g; g.s.mono = true; g.s.arp = arpUp; g.s.arpStep = 0.5; g.s.playing = true; g.s.decay = 0.1f; g.s.sustain = 0; for (int k : { 60, 64, 67 }) g.e->noteOn (k, 0.8f, g.s); g.run (2, block); int hits = 0; for (int i = 1; i < 8; ++i) { const int want[] { 60, 64, 67 }; const auto a = (size_t) ((i * 0.25 + 0.01) * 48000); hits += tone (g.l, a, 3600, keyHz (want[i % 3]), 48000) > 3 * tone (g.l, a, 3600, keyHz (want[(i + 1) % 3]), 48000); } CHECK (hits == 7, "%d of 7 steps right", hits); for (int k : { 60, 64, 67 }) g.e->noteOff (k, g.s); g.run (1); CHECK (g.e->sounding() == 0, "the arpeggio stops"); }
    }
    { Rig g; g.s.ensemble = 1; g.e->noteOn (60, 0.8f, g.s); g.run (1); double d = 0, m = 0; for (size_t i = 24000; i < 48000; ++i) { d += std::pow (g.l[i] - g.r[i], 2); m += std::pow (g.l[i] + g.r[i], 2); } CHECK (d > m * 0.02, "the chorus is wide"); }
    { Rig g; g.s.life = 0.5f; g.s.cutoff = 400; g.s.envelope = 0.4f; g.s.saw = 0; g.s.sub = 0; g.s.pulse = 0; g.s.noise = 0; g.s.resonance = 0.3f; g.s.sub = 0.4f; g.s.attack = 0.01f; for (int i = 0; i < 80; ++i) { g.e->noteOn (36 + (i * 7) % 30, 0.7f, g.s); if (i % 2) g.e->noteOff (36 + ((i - 1) * 7) % 30, g.s); g.s.cutoff = 300.0f + 200.0f * (float) (i % 4); g.run (0.05); } float j = 0, top = 0; for (size_t i = 1; i < g.l.size(); ++i) { j = std::max (j, std::abs (g.l[i] - g.l[i - 1])); top = std::max (top, std::abs (g.l[i])); } std::printf ("biggest step %.3f, peak %.2f\n", j, top); CHECK (j < 0.3f && top < 1, "a click"); }
    { Rig g; g.s.pulse = g.s.sub = 0.6f; g.s.noise = 0.1f; g.s.ensemble = 2; g.s.life = 0.5f; g.s.room = g.s.warmth = 0.4f; for (int i = 0; i < 6; ++i) g.e->noteOn (40 + 5 * i, 0.8f, g.s); g.l.reserve (500000); g.r.reserve (500000); const auto t = std::chrono::steady_clock::now(); g.run (8, 64); std::printf ("six notes with everything on: %.1f%% of one core\n", std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count() / 8 * 100); for (float x : g.l) CHECK (std::isfinite (x), "not a number"); }
    {   // the Meridian: tuning of both oscillators, folding when synced, its own filter envelope, eight notes, both slopes, the arpeggio over octaves
        auto rig = [] { auto g = std::make_unique<Rig>(); g->s.two = true; g->s.notes = 8; g->s.fSustain = 1; return g; };
        for (int which = 0; which < 2; ++which) { auto g = rig(); g->s.saw = which == 0; g->s.level2 = which == 1; g->s.octave2 = 0; g->e->noteOn (60, 0.8f, g->s); g->run (1.4); double best = 0, at = 0; for (double c = -5; c <= 5; ++c) { const double v = tone (g->l, 14400, 48000, keyHz (60) * std::exp2 (c / 1200), 48000); if (v > best) { best = v; at = c; } } CHECK (std::abs (at) <= 1, "oscillator %d is %.0f cents off", which + 1, at); }
        for (int kind = 0; kind < 3; ++kind) { auto g = rig(); g->s.sync = kind == 1; g->s.pitchEnvelope = kind == 1 ? 7.3f : 0; g->s.pulse = kind == 2; g->s.saw = kind != 2; g->s.width = 0.7f; g->e->noteOn (91, 0.8f, g->s); g->run (0.6); const double base = keyHz (91); double worst = 0, top = 0; for (double f = 60; f < 16000; f += 31) { const double v = tone (g->l, 9600, 9600, f, 48000); if (std::abs (f / base - std::round (f / base)) * base < 35) { top = std::max (top, v); continue; } worst = std::max (worst, v); } top = std::max (top, tone (g->l, 9600, 9600, base, 48000)); std::printf ("folding of the pair, %s: %.0f dB\n", kind == 0 ? "saw" : kind == 1 ? "synced" : "pulse", 20 * std::log10 (worst / top)); CHECK (20 * std::log10 (worst / top) < -45, "the pair folds"); }
        { auto g = rig(); g->s.cutoff = 200; g->s.envelope = 0.6f; g->s.fDecay = 0.2f; g->s.fSustain = 0; g->e->noteOn (48, 0.8f, g->s); g->run (1); CHECK (tone (g->l, 960, 4800, keyHz (48) * 10, 48000) > 10 * tone (g->l, 38400, 4800, keyHz (48) * 10, 48000) && g->level (0.8, 1) > -40, "the filter closes while the note stays"); }
        { double y[2]; for (int o = 0; o < 2; ++o) { auto g = rig(); g->s.saw = 0; g->s.level2 = 0.05f; g->s.wave2 = secondSine; g->s.cutoff = 250; g->s.gentle = true; g->e->noteOn (72 + 12 * o, 0.8f, g->s); g->run (0.6); y[o] = 20 * std::log10 (tone (g->l, 9600, 9600, keyHz (72 + 12 * o), 48000)); } std::printf ("the gentle slope: %.1f dB an octave\n", y[0] - y[1]); CHECK (y[0] - y[1] > 9 && y[0] - y[1] < 14, "gentle slope"); }
        { auto g = rig(); for (int i = 0; i < 9; ++i) g->e->noteOn (40 + 5 * i, 0.8f, g->s); g->run (0.2); CHECK (g->e->sounding() == 8, "eight notes"); for (int i = 0; i < 9; ++i) g->e->noteOff (40 + 5 * i, g->s); g->run (1); CHECK (g->e->sounding() == 0, "all let go"); }
        { auto g = rig(); g->s.arp = arpUp; g->s.span = 2; g->s.arpStep = 0.5; g->s.release = 0.05f; g->e->noteOn (57, 0.8f, g->s); g->run (1.0); CHECK (tone (g->l, 960, 7200, keyHz (57), 48000) > 0.03 && tone (g->l, 12960, 7200, keyHz (69), 48000) > 3 * tone (g->l, 12960, 7200, keyHz (57), 48000), "the arpeggio climbs an octave"); g->e->noteOff (57, g->s); g->run (0.6); CHECK (g->e->sounding() == 0, "and stops"); }
        { auto g = rig(); g->s.level2 = 1; g->s.pulse = 1; g->s.cross = 0.3f; g->s.sync = true; g->s.fine = 6; g->s.life = 0.5f; g->s.room = g->s.chorus = g->s.warmth = 0.4f; for (int i = 0; i < 8; ++i) g->e->noteOn (40 + 5 * i, 0.8f, g->s); g->l.reserve (500000); g->r.reserve (500000); const auto t = std::chrono::steady_clock::now(); g->run (8, 64); std::printf ("eight notes of two oscillators with everything on: %.1f%% of one core\n", std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count() / 8 * 100); for (float x : g->l) CHECK (std::isfinite (x), "not a number"); }
    }
    std::printf (fails ? "%d FAILURES\n" : "All analog tests passed\n", fails); return fails ? 1 : 0;
}
