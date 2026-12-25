#pragma once
// What every synth in The Synthorium leaves through: a warm amplifier, a slow chorus, a room and a level. Plain C++, no framework.
#include <algorithm>
#include <array>
#include <cmath>
#include <atomic>
#include <cstdint>
#include <utility>
#include <vector>

namespace synthorium
{
constexpr double pi = 3.14159265358979323846;
inline double keyHz (double key) { return 440.0 * std::pow (2.0, (key - 69) / 12); }
inline float gain (float db) { return db <= -89.0f ? 0.0f : std::pow (10.0f, db * 0.05f); }
struct Glow { std::atomic<float> hz { 0 }, cutoff { 0 }, level { 0 }; };                                                        // for the picture: one note
struct Finish { float warmth = 0.3f, chorus = 0.2f, room = 0.2f, level = 1; };
struct Halver                               // from twice the sample rate back to the normal one
{
    static constexpr int taps = 48; std::array<float, (size_t) taps> fir {}; std::array<float, 2 * (size_t) taps> old {}; int at = 0;
    Halver()
    {
        double sum = 0; for (int i = 0; i < taps; ++i) { const double x = i - (taps - 1) / 2.0, w = 0.42 - 0.5 * std::cos (2 * pi * (i + 0.5) / taps) + 0.08 * std::cos (4 * pi * (i + 0.5) / taps); fir[(size_t) i] = (float) (w * std::sin (pi * 0.46 * x) / (pi * x)); sum += fir[(size_t) i]; }
        for (auto& f : fir) f /= (float) sum;
    }
    void clear() { old = {}; }
    void push (float v) { old[(size_t) at] = v; old[(size_t) (at + taps)] = v; at = (at + 1) % taps; }
    float operator() (float a, float b) { push (a); push (b); float y = 0; const float* q = old.data() + at; for (int i = 0; i < taps; ++i) y += q[i] * fir[(size_t) i]; return y; }
};
inline float blep (double t, double dt) { if (t < dt) { const double x = t / dt; return (float) (x + x - x * x - 1); } if (t > 1 - dt) { const double x = (t - 1) / dt; return (float) (x * x + x + x + 1); } return 0; }      // rounds a jump of 2 at 0
struct Dice { uint32_t s = 0x2545f491; float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); } float both() { return 2 * (*this)() - 1; } };

// ---------------------------------------------------------------- the way out: warmth, chorus, room
struct Output
{
    double fs = 48000; std::array<double, 2> last {}, lastF {}; std::array<float, 2> dcIn {}, dcOut {}, soft {}; float warm = 0, lfo = 0, cho = 0, rm = 0, lev = 1; bool fresh = true;
    std::vector<float> line[2], tank[8]; int at = 0; std::array<int, 8> len {}, pos {}; std::array<float, 8> damp {}; float bass = 0;
    void prepare (double rate)
    {
        fs = rate; for (auto& l : line) l.assign (8192 << (rate > 50000 ? 1 : 0) << (rate > 100000 ? 1 : 0), 0.0f);
        static constexpr double times[8] { 31.7, 37.3, 41.9, 47.1, 53.3, 59.9, 67.7, 73.1 }; for (size_t i = 0; i < 8; ++i) { len[i] = (int) (times[i] * rate / 1000); tank[i].assign ((size_t) len[i], 0.0f); }
    }
    void clear() { for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f); for (auto& t : tank) std::fill (t.begin(), t.end(), 0.0f); pos = {}; damp = {}; last = {}; lastF = {}; dcIn = {}; dcOut = {}; soft = {}; fresh = true; }
    static double area (double x) { const double a = std::abs (x); return a + std::log1p (std::exp (-2 * a)) - 0.6931471805599453; }       // of the hyperbolic tangent
    void run (float* l, float* r, int n, const Finish& s)
    {
        const float step = fresh ? 1.0f : 0.15f; warm += (s.warmth - warm) * step; cho += (s.chorus - cho) * step; rm += (s.room - rm) * step; const float was = fresh ? s.level : lev; lev += (s.level - lev) * step; const bool begins = std::exchange (fresh, false);
        float* ch[2] { l, r }; const double push = 0.35 + 2.6 * warm, bias = 0.18 * warm, base = std::tanh (bias), makeup = (0.35 + 1.55 * warm) / push / (0.35 + 1.55 * warm) * (1 + 0.25 * warm); const float cut = 1 - std::exp (-2 * (float) pi * (19000 - 11500 * warm) / (float) fs), pole = 1 - 60 / (float) fs;
        if (begins) { last.fill (bias); lastF.fill (area (bias)); }
        for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i)
        {   // an amplifier that leans a little to one side, by the area under its curve so that nothing folds back
            const double x = ch[c][i] * push + bias, d = x - last[(size_t) c], f = area (x); double y = std::abs (d) > 1e-5 ? (f - lastF[(size_t) c]) / d : std::tanh (0.5 * (x + last[(size_t) c])); last[(size_t) c] = x; lastF[(size_t) c] = f;
            const auto in = (float) ((y - base) * makeup); auto& so = soft[(size_t) c]; so += cut * (in - so); const float h = so - dcIn[(size_t) c] + pole * dcOut[(size_t) c]; dcIn[(size_t) c] = so; dcOut[(size_t) c] = h; ch[c][i] = h;
        }
        const int size = (int) line[0].size(), mask = size - 1; const float ms = (float) fs / 1000;
        for (int i = 0; i < n; ++i)
        {
            line[0][(size_t) at] = l[i]; line[1][(size_t) at] = r[i];
            if (cho > 0.001f)
            {
                lfo += 0.55f / (float) fs; if (lfo >= 1) lfo -= 1; const float tri = 4 * std::abs (lfo - 0.5f) - 1;
                auto read = [&] (int c, float d) { const float p = (float) at - d * ms + (float) size; const int k = (int) p; const float f = p - (float) k; return line[c][(size_t) (k & mask)] * (1 - f) + line[c][(size_t) ((k + 1) & mask)] * f; };
                const float a = read (0, 6.2f + 2.1f * tri), b = read (1, 6.6f - 2.1f * tri), dry = 1 - 0.28f * cho; l[i] = l[i] * dry + a * 0.72f * cho; r[i] = r[i] * dry + b * 0.72f * cho;
            }
            at = (at + 1) & mask;
            if (rm > 0.001f)
            {
                float v[8], sum = 0; for (size_t q = 0; q < 8; ++q) { v[q] = tank[q][(size_t) pos[q]]; damp[q] += 0.42f * (v[q] - damp[q]); v[q] = damp[q]; sum += v[q]; } sum *= 0.25f;
                const float in = 0.22f * rm, keep = 0.80f + 0.13f * rm; for (size_t q = 0; q < 8; ++q) { tank[q][(size_t) pos[q]] = (q % 2 ? r[i] : l[i]) * in + keep * (v[q] - sum); if (++pos[q] >= len[q]) pos[q] = 0; }
                l[i] += (v[0] - v[2] + v[4] - v[6]) * 1.5f; r[i] += (v[1] - v[3] + v[5] - v[7]) * 1.5f;
            }
            const float g = was + (lev - was) * (float) (i + 1) / (float) n; l[i] = limit (l[i] * g); r[i] = limit (r[i] * g);
        }
    }
    static float limit (float x) { const float a = std::abs (x); return a < 0.8f ? x : std::copysign (0.8f + 0.18f * std::tanh ((a - 0.8f) / 0.18f), x); }        // only when far too many notes come at once
};
}
