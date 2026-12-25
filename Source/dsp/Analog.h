#pragma once
// The analog side of The Synthorium: oscillators into a four-stage filter into an amplifier, as on the Japanese synths of the early 1980s. One engine,
// two instruments so far: the Comet '82 (one note, a sub oscillator two octaves down, an arpeggiator) and the Aurora '84 (six notes and a wide stereo
// chorus). It runs at twice the sample rate. Every note has a circuit card of its own, and no two cards are quite alike. Plain C++, no framework.
#include "Output.h"
#include <atomic>
#include <cstring>

namespace synthorium
{
enum LfoShape { lfoTriangle, lfoSquare, lfoRandom, lfoNoise };
enum ArpMode { arpOff, arpUp, arpDown, arpUpDown };
struct AnalogSettings : Finish
{
    bool mono = false, unison = false, legato = false, gate = false;
    int octave = 0, subShape = 0, pwmFrom = 0, lfoShape = 0, thin = 1, ensemble = 0, arp = arpOff; double arpStep = 0.25;      // thin: 0 more bass, 1 as it is, 2 and 3 less. arpStep in quarter notes
    float saw = 1, pulse = 0, sub = 0, noise = 0, width = 0.5f, pwm = 0;
    float cutoff = 2000, resonance = 0, envelope = 0.4f, lfoFilter = 0, follow = 0.5f, touch = 0.3f;
    float attack = 0.002f, decay = 0.5f, sustain = 0.6f, release = 0.2f;
    float lfoRate = 5, lfoDelay = 0, vibrato = 0, glide = 0, life = 0.4f;                                                       // vibrato in cents
    double bpm = 120, beat = 0; bool playing = false;
};
struct Glow { std::atomic<float> hz { 0 }, cutoff { 0 }, level { 0 }; };                                                        // for the picture: one note

class Analog
{
public:
    static constexpr int cards = 6, step = 16;
    std::array<Glow, (size_t) cards> glow;

    void prepare (double rate)
    {
        fs = rate; out.prepare (rate); for (auto& l : line) l.assign (4096 << (rate > 50000 ? 1 : 0) << (rate > 100000 ? 1 : 0), 0.0f);
        double sum = 0; for (int i = 0; i < taps; ++i) { const double x = i - (taps - 1) / 2.0, w = 0.42 - 0.5 * std::cos (2 * pi * (i + 0.5) / taps) + 0.08 * std::cos (4 * pi * (i + 0.5) / taps); fir[(size_t) i] = (float) (w * (std::abs (x) < 1e-9 ? 0.46 : std::sin (pi * 0.46 * x) / (pi * x))); sum += fir[(size_t) i]; } for (auto& f : fir) f /= (float) sum;
        Dice maker { 0x1931u }; for (auto& c : card) { c.offPitch = maker.both(); c.offCut = maker.both(); c.offTime = maker.both(); c.offWidth = maker.both(); c.offGain = maker.both(); }       // the same six cards every time
        panic();
    }
    void panic() { for (auto& c : card) { c.on = c.down = c.waiting = false; c.env = c.amp = 0; c.s = {}; } for (auto& g : glow) g.level = 0; held.clear(); pedal = false; old = {}; for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f); wetLow = {}; hp = {}; out.clear(); arpKey = -1; lastKey = -1; }
    void setPedal (bool d) { pedal = d; if (! d) { for (auto& c : card) if (c.waiting) { c.waiting = false; c.down = false; } if (! letGo.empty()) { for (int k : letGo) drop (k); letGo.clear(); } } }
    void setBend (float semis) { bend = semis; }
    void setWheel (float w) { wheel = w; }
    void setPressure (float p) { pressure = p; }
    int sounding() const { int n = 0; for (auto& c : card) n += c.on; return n; }

    void noteOn (int key, float touch, const AnalogSettings& s)
    {
        if (held.empty()) { sinceFirst = 0; arpAt = -1; arpCount = 0; arpClock = 0; }
        letGo.erase (std::remove (letGo.begin(), letGo.end(), key), letGo.end()); const bool more = ! held.empty(); held.erase (std::remove_if (held.begin(), held.end(), [key] (auto& h) { return h.key == key; }), held.end()); if (held.size() < 64) held.push_back ({ key, touch });
        if (s.mono) { if (s.arp == arpOff) sound (card[0], key, touch, s, more && s.legato); return; }
        if (s.unison) { for (auto& c : card) sound (c, key, touch, s, more && s.legato); return; }
        Card* pick = nullptr; for (auto& c : card) if (c.on && c.key == key) pick = &c;
        if (pick == nullptr) for (int i = 0; i < cards; ++i) { auto& c = card[(size_t) ((next + i) % cards)]; if (! c.on) { pick = &c; next = (next + i + 1) % cards; break; } }
        if (pick == nullptr) { for (auto& c : card) if (pick == nullptr || (pick->down && ! c.down) || (pick->down == c.down && c.born < pick->born)) pick = &c; }
        sound (*pick, key, touch, s, false);
    }
    void noteOff (int key, const AnalogSettings& s)
    {
        if (s.mono || s.unison) { if (pedal) { letGo.push_back (key); return; } drop (key); if (s.arp != arpOff && s.mono) return; if (held.empty()) { for (auto& c : card) c.down = false; } else if (card[0].key == key) for (int i = 0; i < (s.mono ? 1 : cards); ++i) sound (card[(size_t) i], held.back().key, held.back().touch, s, true); return; }
        drop (key); for (auto& c : card) if (c.on && c.down && c.key == key) { if (pedal) c.waiting = true; else c.down = false; }
    }

    void render (float* left, float* right, int total, const AnalogSettings& s)
    {
        for (int done = 0; done < total;)
        {
            const int n = std::min (step, total - done); std::array<float, (size_t) step * 2> sum {}; const float dt = (float) n / (float) fs;
            wheelNow += (wheel - wheelNow) * 0.02f; pressNow += (pressure - pressNow) * 0.02f; bendNow += (bend - bendNow) * 0.08f; sinceFirst += dt;
            if (s.mono) { if (s.arp != arpOff) turnArp (s, done, n); else if (arpKey >= 0) { arpKey = -1; card[0].down = false; } } if (s.mono && held.empty() && letGo.empty()) card[0].down = false;
            lfo += s.lfoRate * dt; if (lfo >= 1) { lfo -= std::floor (lfo); random = dice.both(); } const float tri = 4 * std::abs (lfo - 0.5f) - 1, wave = s.lfoShape == lfoSquare ? (lfo < 0.5f ? 1.0f : -1.0f) : s.lfoShape == lfoRandom ? random : s.lfoShape == lfoNoise ? dice.both() : -tri;
            lfoNow += (wave - lfoNow) * (s.lfoShape == lfoTriangle ? 1.0f : 0.5f); const float fade = s.lfoDelay < 0.01f ? 1.0f : std::clamp ((sinceFirst - s.lfoDelay * 0.7f) / (s.lfoDelay * 0.6f + 0.02f), 0.0f, 1.0f);
            for (int i = 0; i < cards; ++i) if (card[(size_t) i].on) play (card[(size_t) i], glow[(size_t) i], sum.data(), 2 * n, s, lfoNow * fade, tri * -0.5f + 0.5f, dt);
            float l[step], r[step]; for (int i = 0; i < n; ++i) { const float y = down (sum[(size_t) (2 * i)], sum[(size_t) (2 * i + 1)]); l[i] = r[i] = s.mono ? y : bassCut (y, s.thin); }
            if (! s.mono) ensemble (l, r, n, s.ensemble);
            out.run (l, r, n, s); std::memcpy (left + done, l, sizeof (float) * (size_t) n); std::memcpy (right + done, r, sizeof (float) * (size_t) n); done += n;
        }
    }

private:
    struct Card
    {
        bool on = false, down = false, waiting = false, rising = false; int key = 60; uint64_t born = 0; float touch = 0.8f, pitch = 60, env = 0, amp = 0, drift = 0, driftTo = 0, driftLeft = 0;
        float offPitch = 0, offCut = 0, offTime = 0, offWidth = 0, offGain = 0; double phase = 0; uint32_t cycle = 0; std::array<float, 4> s {}; float g = 0.01f, noise = 0, dc = 0; bool fresh = true;
    };
    struct Held { int key; float touch; };

    void drop (int key) { held.erase (std::remove_if (held.begin(), held.end(), [key] (auto& h) { return h.key == key; }), held.end()); }
    void sound (Card& c, int key, float touch, const AnalogSettings& s, bool tied)
    {
        c.pitch = s.glide > 0.001f && lastKey >= 0 ? (c.on || s.mono || s.unison ? c.pitch : (float) lastKey) : (float) key; if (! c.on && ! s.mono) { c.phase = dice(); c.fresh = true; } if (! c.on) c.fresh = true;
        c.key = key; lastKey = key; c.on = c.down = true; c.waiting = false; c.born = ++count; if (! tied) { c.touch = touch; c.rising = true; }
    }
    void turnArp (const AnalogSettings& s, int offset, int n)
    {
        if (held.empty()) { if (arpKey >= 0) { card[0].down = false; arpKey = -1; } return; }
        const double per = s.bpm / 60 / fs, at = s.playing ? s.beat + offset * per : arpClock; arpClock += n * per; const auto now = (int64_t) std::floor (at / s.arpStep + 1e-6);
        if (now != arpAt)
        {
            arpAt = now; std::array<int, 64> k {}; int size = 0; for (auto& h : held) k[(size_t) size++] = h.key; std::sort (k.begin(), k.begin() + size); const int turn = s.arp == arpUpDown && size > 1 ? 2 * size - 2 : size; int i = arpCount++ % turn;
            if (s.arp == arpDown) i = size - 1 - i; else if (i >= size) i = turn - i; arpKey = k[(size_t) i]; float touch = 0.8f; for (auto& h : held) if (h.key == arpKey) touch = h.touch; sound (card[0], arpKey, touch, s, false);
        }
        else if (at / s.arpStep - (double) now > 0.55 && card[0].down) card[0].down = false;
    }
    static float blep (double t, double dt) { if (t < dt) { const double x = t / dt; return (float) (x + x - x * x - 1); } if (t > 1 - dt) { const double x = (t - 1) / dt; return (float) (x * x + x + x + 1); } return 0; }
    static float clip (float x) { x = std::clamp (x, -3.0f, 3.0f); const float q = x * x; return x * (27 + q) / (27 + 9 * q); }
    static float subAt (int shape, uint32_t cycle) { return shape == 0 ? (cycle & 1 ? -1.0f : 1.0f) : shape == 1 ? (cycle & 2 ? -1.0f : 1.0f) : ((cycle & 3) == 0 ? 1.0f : -1.0f); }

    void play (Card& c, Glow& shown, float* sum, int n, const AnalogSettings& s, float lfoIn, float lfoUp, float dt)
    {
        const double rate = 2 * fs; const float life = s.life, slow = 1 + 0.06f * c.offTime * life;
        if (c.pitch != (float) c.key) { const float d = (float) c.key - c.pitch; c.pitch = s.glide < 0.001f || std::abs (d) < 0.003f ? (float) c.key : c.pitch + d * (1 - std::exp (-dt * 4.0f / s.glide)); }
        c.driftLeft -= dt; if (c.driftLeft <= 0) { c.driftTo = dice.both(); c.driftLeft = 0.2f + 0.9f * dice(); } c.drift += (c.driftTo - c.drift) * std::min (1.0f, dt * 1.5f);
        const float tune = s.unison ? c.offPitch * 14 * life : s.mono ? c.drift * 5 * life : (c.offPitch * 1.5f + c.drift * 1.2f) * life;           // cents
        const double hz = keyHz ((double) c.pitch + 12 * s.octave + bendNow + (tune + lfoIn * (s.vibrato + 45 * wheelNow)) / 100), inc = std::min (0.45, hz / rate);

        // the envelope: a capacitor filling towards more than it is allowed to hold, then draining to the sustain
        const bool down = c.down || c.waiting; const float was = c.env;
        if (down && c.rising) { const float tau = std::max (0.0008f, s.attack * slow) / 1.25f; c.env += (1.4f - c.env) * (1 - std::exp (-dt / tau)); if (c.env >= 1) { c.env = 1; c.rising = false; } }
        else { const float aim = down ? s.sustain : 0.0f, tau = std::max (0.002f, (down ? s.decay : s.release) * slow) / 4.6f; c.env = aim + (c.env - aim) * std::exp (-dt / tau); if (! down) c.rising = false; }
        const float loud = (s.gate ? (down ? 1.0f : 0.0f) : c.env) * (1 - s.touch * 0.75f * (1 - c.touch)) * (1 + 0.06f * c.offGain * life), from = c.amp; c.amp += (loud - c.amp) * (1 - std::exp (-dt / 0.0007f));

        const float octaves = 9.0f * s.envelope * 0.5f * (was + c.env) + 3.5f * s.lfoFilter * lfoIn + s.follow * ((float) c.pitch + bendNow - 60) / 12 + s.touch * 2.2f * (c.touch - 0.75f) + 1.6f * pressNow + 0.22f * c.offCut * life + 0.05f * c.drift * life;
        const float cut = std::clamp (s.cutoff * std::exp2 (octaves), 12.0f, (float) (fs * 0.44)), goal = (float) std::tan (pi * cut / rate); if (c.fresh) { c.g = goal; c.fresh = false; } const float k = 4.25f * s.resonance * (2 - s.resonance) * (1 - 0.02f * std::abs (c.offCut) * life), makeup = 1 + (s.mono ? 0.42f : 0.30f) * k;
        const float width = std::clamp (s.width + s.pwm * (s.pwmFrom == 0 ? 0.0f : (s.pwmFrom == 1 ? lfoUp : c.env) * (0.95f - s.width)) + 0.006f * c.offWidth * life, 0.5f, 0.965f);
        const float dg = (goal - c.g) / (float) n, da = (c.amp - from) / (float) n, share = (s.unison ? 0.42f : 1.0f) * 0.34f, keep = 1 - (float) (2 * pi * 8 / rate); float a = from;
        const bool useSaw = s.saw > 0.001f, usePulse = s.pulse > 0.001f, useSub = s.sub > 0.001f; const float hiss = s.noise * 0.9f, hissCut = (float) (1 - std::exp (-2 * pi * 9000 / rate));
        for (int i = 0; i < n; ++i)
        {
            c.phase += inc; if (c.phase >= 1) { c.phase -= 1; ++c.cycle; } const double t = c.phase; const float edge = blep (t, inc); float x = 0;
            if (useSaw) x += s.saw * ((float) (1 - 2 * t) + edge);
            if (usePulse) { double q = t - width; if (q < 0) q += 1; x += s.pulse * ((t < width ? 1.0f : -1.0f) + edge - blep (q, inc) - (2 * width - 1)); }
            if (useSub) { const float now = subAt (s.subShape, c.cycle); float jump = 0; if (edge != 0) jump = t < 0.5 ? now - subAt (s.subShape, c.cycle - 1) : subAt (s.subShape, c.cycle + 1) - now; x += s.sub * (now + 0.5f * jump * edge + (s.subShape == 2 ? 0.5f : 0.0f)); }
            if (hiss > 0) { c.noise += hissCut * (dice.both() * 1.6f - c.noise); x += hiss * c.noise; }
            c.g += dg; a += da; const float g = c.g, h = 1 / (1 + g), G = g * h, G2 = G * G; auto& z = c.s;
            // four stages, solved together, with the feedback leaning into its limiter as it starts to sing
            const float S = h * (G2 * G * z[0] + G2 * z[1] + G * z[2] + z[3]), in = x * 0.55f * makeup; float u = (in - k * S) / (1 + k * G2 * G2); u = clip (u) + 1e-9f;
            for (auto& q : z) { const float v = (u - q) * G, y = v + q; q = y + v; u = y; }
            c.dc = keep * c.dc + (1 - keep) * u; sum[i] += (u - c.dc) * a * share * 1.6f;
        }
        c.g = goal; shown.hz.store ((float) hz, std::memory_order_relaxed); shown.cutoff.store (cut, std::memory_order_relaxed);
        if (! down && c.amp < 2e-5f && c.env < 1e-3f) { c.on = false; c.amp = 0; c.env = 0; c.s = {}; shown.level.store (0, std::memory_order_relaxed); } else shown.level.store (c.amp, std::memory_order_relaxed);
    }

    float down (float a, float b)               // back to the normal rate
    {
        old[(size_t) oldAt] = a; old[(size_t) (oldAt + taps)] = a; oldAt = (oldAt + 1) % taps; old[(size_t) oldAt] = b; old[(size_t) (oldAt + taps)] = b; oldAt = (oldAt + 1) % taps;
        float y = 0; const float* q = old.data() + oldAt; for (int i = 0; i < taps; ++i) y += q[i] * fir[(size_t) i]; return y;
    }
    float bassCut (float x, int how)            // 47 k into 15 n and 4.7 n, as on the 1984 board; the first position lifts the bass instead
    {
        const float f = how == 2 ? 225.75f : how == 3 ? 720.5f : 110.0f; if (how == 1) { hp[0] += (float) (2 * pi * 110 / fs) * (x - hp[0]); return x; }
        hp[0] += (1 - std::exp (-2 * (float) pi * f / (float) fs)) * (x - hp[0]); return how == 0 ? x + 0.9f * hp[0] : x - hp[0];
    }
    void ensemble (float* l, float* r, int n, int which)
    {   // two bucket-brigade lines swept in opposite directions, one for each side
        const int size = (int) line[0].size(), mask = size - 1; const float ms = (float) fs / 1000, rate = which == 3 ? 9.75f : which == 2 ? 0.863f : 0.513f, middle = which == 3 ? 3.39f : 3.5f, swing = which == 3 ? 0.17f : 1.85f, low = 1 - std::exp (-2 * (float) pi * 9000 / (float) fs);
        for (int i = 0; i < n; ++i)
        {
            const float x = l[i]; line[0][(size_t) at] = x; mixNow += ((which > 0 ? 1.0f : 0.0f) - mixNow) * 0.001f; sweep += rate / (float) fs; if (sweep >= 1) sweep -= 1;
            if (mixNow > 0.0005f)
            {
                const float tri = 4 * std::abs (sweep - 0.5f) - 1; swingNow += (swing - swingNow) * 0.0005f; auto tap = [&] (float d, size_t c) { const float p = (float) at - d * ms + (float) size; const int k = (int) p; const float f = p - (float) k; const float v = line[0][(size_t) (k & mask)] * (1 - f) + line[0][(size_t) ((k + 1) & mask)] * f; auto& w = wetLow[c]; w[0] += low * (v - w[0]); w[1] += low * (w[0] - w[1]); return w[1]; };
                const float a = tap (middle + swingNow * tri, 0), b = tap (middle - swingNow * tri, 1), dry = 1 - 0.36f * mixNow; l[i] = x * dry + 0.62f * mixNow * a; r[i] = x * dry + 0.62f * mixNow * b;
            }
            at = (at + 1) & mask;
        }
    }

    static constexpr int taps = 48; std::array<float, (size_t) taps> fir {}; std::array<float, 2 * (size_t) taps> old {}; int oldAt = 0;
    double fs = 48000; std::array<Card, (size_t) cards> card; std::vector<Held> held = [] { std::vector<Held> v; v.reserve (128); return v; }(); std::vector<int> letGo = [] { std::vector<int> v; v.reserve (256); return v; }();
    uint64_t count = 0; int next = 0, lastKey = -1, arpKey = -1, arpCount = 0, at = 0; int64_t arpAt = -1; double arpClock = 0; bool pedal = false;
    float bend = 0, wheel = 0, pressure = 0, bendNow = 0, wheelNow = 0, pressNow = 0, lfo = 0, lfoNow = 0, random = 0, sinceFirst = 0, sweep = 0, mixNow = 0, swingNow = 1.85f; std::vector<float> line[1]; std::array<std::array<float, 2>, 2> wetLow {}; std::array<float, 1> hp {}; Dice dice; Output out;
};
}
