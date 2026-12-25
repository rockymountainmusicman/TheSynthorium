#pragma once
// The engine of the Constellation '82. Up to sixteen notes, each with up to sixteen oscillators from two voices (Voices.h). Nothing is sampled and nothing
// is worked out in advance, so a note costs only the oscillators it uses. What keeps it alive: every oscillator drifts by itself,
// no two notes start alike, and everything leaves through a warm output stage. Plain C++, no framework.
#include "Voices.h"
#include <atomic>
#include <cstdint>
#include <cstring>
#include <utility>

namespace synthorium
{
constexpr double pi = 3.14159265358979323846;
constexpr int chunk = 32, maxNotes = 16, noteSlots = 24, noteOscs = 2 * maxOscs;
inline double keyHz (double key) { return 440.0 * std::pow (2.0, (key - 69) / 12); }
inline float gain (float db) { return db <= -89.0f ? 0.0f : std::pow (10.0f, db * 0.05f); }

enum Layering { oneVoice, together, split };
struct Settings
{
    int mode = oneVoice, splitKey = 60, octave = 0; float mix = 0.5f, detune = 0;                    // the second voice
    float timbre = 0.5f, timbreTouch = 0.7f, loudTouch = 0.6f, metal = 1, bright = 0, life = 0.4f;
    float attack = 0, decay = 1, release = 1, glide = 0;                                             // attack in seconds on top, the others are factors
    float vibSpeed = 5, vibDepth = 0, vibDelay = 0.4f, warmth = 0.3f, chorus = 0.2f, room = 0.2f, level = 1;
};

struct Tables
{
    static constexpr int bits = 12, size = 1 << bits, triangles = 6;
    std::array<std::array<float, size + 1>, triangles> wave {};         // 0 is the sine; the others are triangles with more and more partials
    static constexpr int most[triangles] { 1, 3, 5, 9, 17, 33 };
    Tables() { for (int t = 0; t < triangles; ++t) { double top = 0; std::array<double, size> x {}; for (int i = 0; i < size; ++i) { for (int n = 1, s = 1; n <= most[t]; n += 2, s = -s) x[(size_t) i] += s * std::sin (2 * pi * n * i / size) / (n * n); top = std::max (top, std::abs (x[(size_t) i])); } for (int i = 0; i <= size; ++i) wave[(size_t) t][(size_t) i] = (float) (x[(size_t) (i % size)] / top); } }
    static const Tables& get() { static const Tables t; return t; }
    static float look (const float* w, uint32_t phase) { const auto i = phase >> (32 - bits); const float f = (float) (phase & ((1u << (32 - bits)) - 1)) * (1.0f / (float) (1u << (32 - bits))); return w[i] + f * (w[i + 1] - w[i]); }
};
struct Dice { uint32_t s = 0x2545f491; float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.0f / 16777216.0f); } float both() { return 2 * (*this)() - 1; } };

// ---------------------------------------------------------------- one envelope on its way
struct Walker
{
    const Env* e = nullptr; int i = 0; float t = 0, from = 0, now = 0; bool levels = true, done = true;
    void start (const Env& env, bool isLevel) { e = &env; i = 0; t = 0; from = now = 0; levels = isLevel; done = env.n == 0; }
    // on by ms. x: between the soft and the hard version. Levels come out as a factor, pitch in cents
    float walk (float ms, float x, float speed, float added, bool down)
    {
        for (int guard = 0; ! done && guard < 40; ++guard)
        {
            const auto& p = e->p[(size_t) i]; const float v = p.v + x * (p.vHard - p.v), aim = levels ? gain (v) : v, first = i == 0 ? added : 0.0f;
            const float len = std::max (0.0f, (p.ms + x * (p.msHard - p.ms)) * (i == 0 ? 1.0f : speed) + first);
            if (t + ms < len)
            {
                t += ms; const float q = t / len;
                now = ! levels || aim >= from || from <= 0 ? from + q * (aim - from) : from * std::pow (std::max (aim, 1.0e-5f) / from, q);     // up in a straight line, down as a real sound dies
                return now;
            }
            ms -= std::max (0.0f, len - t); t = 0; now = from = aim;
            if (i == e->sustain && down) { if (e->loop < 0) { ms = 0; return now; } i = e->loop; continue; }
            if (++i >= e->n) done = true;
        }
        return now;
    }
};

struct Star { std::atomic<float> hz { 0 }, level { 0 }; };              // for the picture: one oscillator that is being heard

class Sky
{
public:
    std::array<Star, (size_t) (noteSlots * noteOscs)> stars;

    void prepare (double rate) { fs = rate; Tables::get(); voices(); out.prepare (rate); panic(); }
    void panic() { for (auto& n : notes) n.on = false; out.clear(); for (auto& s : stars) s.level = 0; pedal = false; lastKey = -1; }
    void setPedal (bool d) { pedal = d; if (! d) for (auto& n : notes) if (n.on && n.waiting) { n.waiting = false; n.down = false; } }
    void setBend (float semis) { bend = semis; }
    void setWheel (float w) { wheel = w; }
    void setPressure (float p) { pressure = p; }
    int sounding() const { int c = 0; for (auto& n : notes) c += n.on; return c; }

    void noteOn (int key, float touch, int first, int second, const Settings& s)
    {
        for (auto& n : notes) if (n.on && n.key == key && (n.down || n.waiting)) { n.down = n.waiting = false; n.quick = std::max (n.quick, 1); }        // the same string again: the old sound goes quickly
        int playing = 0; Note* oldest = nullptr; for (auto& n : notes) if (n.on && n.quick < 2) { ++playing; if (oldest == nullptr || (oldest->down && ! n.down) || (oldest->down == n.down && n.born < oldest->born)) oldest = &n; }
        if (playing >= maxNotes) { oldest->quick = 2; oldest->down = false; }
        Note* free = nullptr; for (auto& n : notes) if (! n.on) { free = &n; break; }
        if (free == nullptr) { free = &notes[0]; for (auto& n : notes) if (n.born < free->born) free = &n; }

        auto& n = *free; n = {}; n.on = n.down = true; n.key = key; n.born = ++count; n.touch = touch; n.pitch = lastKey >= 0 && s.glide > 0.001f ? lastPitch : (float) key; lastKey = key;
        const float life = s.life; n.detune = dice.both() * 3.0f * life; n.late = 1 + dice.both() * 0.08f * life; n.loud = gain (dice.both() * 0.9f * life);
        const auto& all = voices(); auto put = [&] (int which, int base, float g, float semis)
        {
            const auto& v = all[(size_t) std::clamp (which, 0, (int) all.size() - 1)]; n.voice[base > 0] = &v; n.share[base > 0] = g * gain (v.trim); n.shift[base > 0] = semis;
            for (size_t i = 0; i < v.oscs.size() && i < maxOscs; ++i)
            {
                auto& o = n.osc[(size_t) base + i]; const auto& q = v.oscs[i]; o.q = &q; o.level.start (q.level, true); o.pitch.start (q.pitch, false); o.phase = (uint32_t) (dice() * life * 4294967040.0f);
                o.drift = dice.both(); o.driftTo = dice.both(); o.driftLeft = 0.1f + 0.6f * dice(); o.gone = 1; o.g = 0; o.live = true;
            }
        };
        const bool low = key < s.splitKey;
        if (s.mode == oneVoice || (s.mode == split && low)) put (first, 0, 1, 0);
        else if (s.mode == split) put (second, maxOscs, 1, 12.0f * (float) s.octave + s.detune / 100);
        else { put (first, 0, std::cos (0.5f * (float) pi * s.mix) * 1.0f, 0); put (second, maxOscs, std::sin (0.5f * (float) pi * s.mix) * 1.0f, 12.0f * (float) s.octave + s.detune / 100); }
    }
    void noteOff (int key) { for (auto& n : notes) if (n.on && n.key == key && n.down && ! n.waiting) { if (pedal) n.waiting = true; else n.down = false; } }

    void render (float* left, float* right, int total, const Settings& s)
    {
        while (total > 0)
        {
            const int n = std::min (chunk, total); float l[chunk] {}, r[chunk] {};
            wheelNow += (wheel - wheelNow) * 0.02f; pressNow += (pressure - pressNow) * 0.02f; bendNow += (bend - bendNow) * 0.12f;
            vibPhase += s.vibSpeed * (float) n / (float) fs; vibPhase -= std::floor (vibPhase);
            for (size_t i = 0; i < notes.size(); ++i) if (notes[i].on) play (notes[i], (int) i, l, r, n, s);
            out.run (l, r, n, s);
            std::memcpy (left, l, sizeof (float) * (size_t) n); std::memcpy (right, r, sizeof (float) * (size_t) n); left += n; right += n; total -= n;
        }
    }

private:
    struct Tone { const Osc* q = nullptr; Walker level, pitch; uint32_t phase = 0; float drift = 0, driftTo = 0, driftLeft = 0, gone = 1, g = 0, gl = 0, gr = 0; bool live = false; };
    struct Note { bool on = false, down = false, waiting = false; int key = 60, quick = 0; uint64_t born = 0; float touch = 0, pitch = 60, detune = 0, late = 1, loud = 1, age = 0; const Voice* voice[2] {}; float share[2] {}, shift[2] {}; std::array<Tone, noteOscs> osc {}; };

    void play (Note& n, int slot, float* left, float* right, int count_, const Settings& s)
    {
        const auto& tables = Tables::get(); const float dt = (float) count_ / (float) fs, ms = dt * 1000;
        if (n.pitch != (float) n.key) { const float d = (float) n.key - n.pitch; n.pitch = s.glide < 0.001f || std::abs (d) < 0.003f ? (float) n.key : n.pitch + d * (1 - std::exp (-dt * 4.0f / s.glide)); }
        if ((int) n.key == lastKey) lastPitch = n.pitch;
        n.age += dt; const bool down = n.down || n.waiting;
        const float vibIn = s.vibDelay <= 0.01f ? 1.0f : std::clamp ((n.age - s.vibDelay) / 0.6f, 0.0f, 1.0f), vib = std::sin (2 * (float) pi * vibPhase + 0.7f * s.life * (float) (slot % 5)) * (s.vibDepth * vibIn + 45 * wheelNow);
        const float x = std::clamp (s.timbre + (n.touch - 0.6f) * 1.4f * s.timbreTouch + 0.5f * pressNow, 0.0f, 1.0f), loud = n.loud * gain ((n.touch - 1) * 34 * s.loudTouch) * 0.25f, octaves = ((float) n.key - 60) / 12;
        const float top = (float) std::min (19500.0, fs * 0.45); bool alive = false;
        float wave[maxOscs][chunk]; float into[maxOscs][chunk]; bool bent[maxOscs];
        for (int layer = 0; layer < 2; ++layer)
        {
            if (n.voice[layer] == nullptr) continue;
            const double base = keyHz ((double) n.pitch + n.shift[layer] + bendNow + (vib + n.detune) / 100); std::fill (std::begin (bent), std::end (bent), false);
            for (int i = 0; i < maxOscs; ++i)
            {
                auto& o = n.osc[(size_t) (layer * maxOscs + i)]; if (o.q == nullptr || ! o.live) continue; const auto& q = *o.q;
                o.driftLeft -= dt; if (o.driftLeft <= 0) { o.driftTo = dice.both(); o.driftLeft = 0.15f + 0.7f * dice(); } o.drift += (o.driftTo - o.drift) * std::min (1.0f, dt * 2.2f);
                const float speed = s.decay * n.late * (q.keyTime != 0 ? std::exp2 (-octaves * q.keyTime) : 1.0f), cents = o.pitch.walk (ms, x, 1, 0, down);
                float g = o.level.walk (ms, x, speed, s.attack * 1000, down);
                if (! down) { o.gone *= std::pow (10.0f, -3 * ms / std::max (6.0f, n.quick > 0 ? 40.0f : q.fall * s.release)); g *= o.gone; if (n.quick > 1) g *= std::max (0.0f, o.gone - 0.05f); }
                const double hz = base * q.ratio * std::exp2 ((cents + o.drift * (q.into >= 0 ? 2.0f : 5.0f) * s.life) / 1200) + q.hz * (0.4 + 0.6 * keyHz (n.key) / 261.6);
                g *= (q.soft + x * (q.hard - q.soft)) * (q.slope != 0 ? gain (std::clamp (q.slope * octaves, -60.0f, 12.0f)) : 1.0f);
                const auto step = (uint32_t) (int64_t) (std::clamp (hz / fs, 0.0, 0.5) * 4294967296.0);
                if (q.into > i && q.into < maxOscs)
                {   // it bends another: never so far that the result would fold back (Carson's rule)
                    const auto& c = n.voice[layer]->oscs[(size_t) q.into]; const float room = (float) std::max (0.0, (top - base * c.ratio) / std::max (20.0, hz) - 1.0);
                    g = std::min (g * s.metal, room); const float slide = (g - o.g) / (float) count_; const float* w = tables.wave[0].data(); auto& to = into[q.into]; if (! bent[q.into]) { std::memset (to, 0, sizeof (float) * chunk); bent[q.into] = true; }
                    if (o.g > 1e-5f || g > 1e-5f) for (int k = 0; k < count_; ++k) { o.phase += step; o.g += slide; to[k] += o.g * Tables::look (w, bent[i] ? o.phase + turn (into[i][k]) : o.phase); } else o.phase += step * (uint32_t) count_;
                    o.g = g; if (o.level.done || o.gone < 1e-5f) o.live = o.level.now > 1e-5f && o.gone > 1e-5f; continue;
                }
                const float fade = std::clamp ((top - (float) hz) / (top * 0.12f), 0.0f, 1.0f), tilt = s.bright != 0 && q.ratio > 1 ? gain (std::min (18.0f, s.bright * 0.5f * std::log2 (q.ratio))) : 1.0f;
                g *= fade * tilt * n.share[layer]; const float seen = g; g *= loud;
                int t = 0; if (q.triangle) while (t + 1 < Tables::triangles && (float) hz * (float) Tables::most[t + 1] < top) ++t;
                const float* w = tables.wave[(size_t) t].data(); const float side = 0.25f * (float) pi * (1 + std::clamp (q.side, -1.0f, 1.0f)), gl = g * std::cos (side) * 1.4142f, gr = g * std::sin (side) * 1.4142f, dl = (gl - o.gl) / (float) count_, dr = (gr - o.gr) / (float) count_;
                if (std::abs (o.gl) + std::abs (o.gr) + gl + gr > 1e-7f)
                {
                    if (bent[i]) for (int k = 0; k < count_; ++k) { o.phase += step; wave[i][k] = Tables::look (w, o.phase + turn (into[i][k])); }
                    else for (int k = 0; k < count_; ++k) { o.phase += step; wave[i][k] = Tables::look (w, o.phase); }
                    for (int k = 0; k < count_; ++k) { left[k] += (o.gl + dl * (float) (k + 1)) * wave[i][k]; right[k] += (o.gr + dr * (float) (k + 1)) * wave[i][k]; }
                }
                else o.phase += step * (uint32_t) count_;
                o.gl = gl; o.gr = gr; const bool over = (o.level.done && o.level.now <= 3e-5f) || o.gone < 3e-5f; if (over && gl + gr < 1e-6f) o.live = false; else alive = true;
                auto& star = stars[(size_t) (slot * noteOscs + layer * maxOscs + i)]; star.hz.store ((float) hz, std::memory_order_relaxed); star.level.store (o.live ? seen : 0.0f, std::memory_order_relaxed);
            }
        }
        if (! alive) { n.on = false; for (int i = 0; i < noteOscs; ++i) stars[(size_t) (slot * noteOscs + i)].level = 0; }
    }
    static uint32_t turn (float radians) { return (uint32_t) (int64_t) (radians * 683565275.6f); }      // 2^32 / 2 pi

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
        void run (float* l, float* r, int n, const Settings& s)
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
    } out;

    double fs = 48000; std::array<Note, noteSlots> notes; uint64_t count = 0; bool pedal = false; int lastKey = -1; float lastPitch = 60, bend = 0, wheel = 0, pressure = 0, bendNow = 0, wheelNow = 0, pressNow = 0, vibPhase = 0; Dice dice;
};
}
