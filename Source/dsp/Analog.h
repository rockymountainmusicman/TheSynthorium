#pragma once
// The analog side of The Synthorium: oscillators into a four-stage filter into an amplifier, as on the Japanese synths of the early 1980s. One engine,
// four instruments: the Comet '82 (one note, a sub oscillator two octaves down, an arpeggiator), the Aurora '84 (six notes and a wide stereo
// chorus), the Meridian '81 (eight notes of two oscillators that can bend and restart one another, and an envelope for the filter alone) and the Vulcan '80
// (the same, with up to sixteen circuits stacked on a key, each with its own tuning and place from left to right, and an open two-stage filter). It runs at twice the sample rate. Every note has a circuit card of its own, and no two cards are quite alike. Plain C++, no framework.
#include "Output.h"
#include <atomic>
#include <cstring>

namespace synthorium
{
enum LfoShape { lfoTriangle, lfoSquare, lfoRandom, lfoNoise };
enum ArpMode { arpOff, arpUp, arpDown, arpUpDown, arpRandom };
enum SecondWave { secondSaw, secondPulse, secondTriangle, secondSine };
struct AnalogSettings : Finish
{
    bool mono = false, unison = false, legato = false, gate = false;
    int octave = 0, subShape = 0, pwmFrom = 0, lfoShape = 0, thin = 1, ensemble = 0, arp = arpOff; double arpStep = 0.25;      // thin: 0 more bass, 1 as it is, 2 and 3 less. arpStep in quarter notes
    float saw = 1, pulse = 0, sub = 0, noise = 0, width = 0.5f, pwm = 0;
    float cutoff = 2000, resonance = 0, envelope = 0.4f, lfoFilter = 0, follow = 0.5f, touch = 0.3f;
    float attack = 0.002f, decay = 0.5f, sustain = 0.6f, release = 0.2f;
    bool two = false, sync = false, gentle = false; int notes = 6, wave2 = secondSaw, octave2 = 0, span = 1;                      // two: a second oscillator and a filter envelope of its own. octave2 -3: slow. gentle: 12 dB. span: octaves of the arpeggio
    float level2 = 0, fine = 0, cross = 0, pitchEnvelope = 0, fAttack = 0.002f, fDecay = 0.5f, fSustain = 0.6f, fRelease = 0.2f;   // fine in cents, pitchEnvelope in semitones (first oscillator)
    int stack = 1; float spread = 0, places = 0; bool wide = false, open = false;                                                  // stack: circuits for every key, spread cents apart, places from left to right (wide). open: the gentle slope is a filter of its own that keeps its bass
    float lfoRate = 5, lfoDelay = 0, vibrato = 0, glide = 0, life = 0.4f;                                                       // vibrato in cents
    double bpm = 120, beat = 0; bool playing = false;
};

class Analog
{
public:
    static constexpr int cards = 16, step = 16;
    std::array<Glow, (size_t) cards> glow;

    void prepare (double rate)
    {
        fs = rate; out.prepare (rate); for (auto& l : line) l.assign (4096 << (rate > 50000 ? 1 : 0) << (rate > 100000 ? 1 : 0), 0.0f);
        Dice maker { 0x1931u }; for (auto& c : card) { c.offPitch = maker.both(); c.offCut = maker.both(); c.offTime = maker.both(); c.offWidth = maker.both(); c.offGain = maker.both(); }       // the same cards every time
        panic();
    }
    void panic() { for (auto& c : card) { c.on = c.down = c.waiting = false; c.env = c.env2 = c.amp = 0; c.s = {}; } for (auto& g : glow) g.level = 0; held.clear(); pedal = false; down.clear(); for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f); wetLow = {}; hp = {}; down2.clear(); out.clear(); arpKey = -1; lastKey = -1; }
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
        if (s.arp != arpOff) return;
        if (s.unison) { for (int i = 0; i < s.notes; ++i) sound (card[(size_t) i], key, touch, s, more && s.legato); return; }
        strike (key, touch, s);
    }
    void noteOff (int key, const AnalogSettings& s)
    {
        if (s.mono || s.unison || s.arp != arpOff) { if (pedal) { letGo.push_back (key); return; } drop (key); if (s.arp != arpOff) return; if (held.empty()) { for (auto& c : card) c.down = false; } else if (card[0].key == key) for (int i = 0; i < (s.mono ? 1 : s.notes); ++i) sound (card[(size_t) i], held.back().key, held.back().touch, s, true); return; }
        drop (key); for (auto& c : card) if (c.on && c.down && c.key == key) { if (pedal) c.waiting = true; else c.down = false; }
    }

    void render (float* left, float* right, int total, const AnalogSettings& s)
    {
        for (int done = 0; done < total;)
        {
            const int n = std::min (step, total - done); std::array<float, (size_t) step * 2> sum {}, sumR {}; const float dt = (float) n / (float) fs;
            wheelNow += (wheel - wheelNow) * 0.02f; pressNow += (pressure - pressNow) * 0.02f; bendNow += (bend - bendNow) * 0.08f; sinceFirst += dt;
            if (s.arp != arpOff) turnArp (s, done, n); else if (arpKey >= 0) arpLetGo(); if ((s.mono || s.unison) && held.empty() && letGo.empty()) for (auto& c : card) c.down = false;
            lfo += s.lfoRate * dt; if (lfo >= 1) { lfo -= std::floor (lfo); random = dice.both(); } const float tri = 4 * std::abs (lfo - 0.5f) - 1, wave = s.lfoShape == lfoSquare ? (lfo < 0.5f ? 1.0f : -1.0f) : s.lfoShape == lfoRandom ? random : s.lfoShape == lfoNoise ? dice.both() : -tri;
            lfoNow += (wave - lfoNow) * (s.lfoShape == lfoTriangle ? 1.0f : 0.5f); const float fade = s.lfoDelay < 0.01f ? 1.0f : std::clamp ((sinceFirst - s.lfoDelay * 0.7f) / (s.lfoDelay * 0.6f + 0.02f), 0.0f, 1.0f);
            for (int i = 0; i < cards; ++i) if (card[(size_t) i].on) play (card[(size_t) i], i, glow[(size_t) i], sum.data(), sumR.data(), 2 * n, s, lfoNow * fade, tri * -0.5f + 0.5f, dt);
            float l[step], r[step]; for (int i = 0; i < n; ++i) { const float y = down (sum[(size_t) (2 * i)], sum[(size_t) (2 * i + 1)]); l[i] = r[i] = s.mono ? y : bassCut (y, s.thin, 0); if (s.wide) r[i] = bassCut (down2 (sumR[(size_t) (2 * i)], sumR[(size_t) (2 * i + 1)]), s.thin, 1); }
            if (! s.mono && ! s.wide) ensemble (l, r, n, s.ensemble);
            out.run (l, r, n, s); std::memcpy (left + done, l, sizeof (float) * (size_t) n); std::memcpy (right + done, r, sizeof (float) * (size_t) n); done += n;
        }
    }

private:
    struct Card
    {
        bool on = false, down = false, waiting = false, rising = false, rising2 = false; int key = 60; uint64_t born = 0; float touch = 0.8f, pitch = 60, env = 0, env2 = 0, late = 0, amp = 0, drift = 0, driftTo = 0, driftLeft = 0;
        float offPitch = 0, offCut = 0, offTime = 0, offWidth = 0, offGain = 0; double phase = 0, phase2 = 0; uint32_t cycle = 0; std::array<float, 4> s {}; float g = 0.01f, noise = 0, dc = 0; bool fresh = true;
    };
    struct Held { int key; float touch; };

    void strike (int key, float touch, const AnalogSettings& s) { const auto first = (size_t) (&pick (key, s) - card.data()); for (int j = 0; j < s.stack; ++j) sound (card[first + (size_t) j], key, touch, s, false); }
    Card& pick (int key, const AnalogSettings& s)          // the first of the circuits for this key
    {
        auto at0 = [&] (int i) -> Card& { return card[(size_t) (i * s.stack)]; };
        for (int i = 0; i < s.notes; ++i) if (auto& c = at0 (i); c.on && c.key == key) return c;
        for (int i = 0; i < s.notes; ++i) { auto& c = at0 ((next + i) % s.notes); if (! c.on) { next = (next + i + 1) % s.notes; return c; } }
        Card* old1 = nullptr; for (int i = 0; i < s.notes; ++i) { auto& c = at0 (i); if (old1 == nullptr || (old1->down && ! c.down) || (old1->down == c.down && c.born < old1->born)) old1 = &c; }
        return *old1;
    }
    void drop (int key) { held.erase (std::remove_if (held.begin(), held.end(), [key] (auto& h) { return h.key == key; }), held.end()); }
    void sound (Card& c, int key, float touch, const AnalogSettings& s, bool tied)
    {
        c.pitch = s.glide > 0.001f && lastKey >= 0 ? (c.on || s.mono || s.unison ? c.pitch : (float) lastKey) : (float) key; if (! c.on && ! s.mono) { c.phase = dice(); c.phase2 = dice(); c.late = 0; c.fresh = true; } if (! c.on) c.fresh = true;
        c.key = key; lastKey = key; c.on = c.down = true; c.waiting = false; c.born = ++count; if (! tied) { c.touch = touch; c.rising = c.rising2 = true; }
    }
    void arpLetGo() { for (auto& c : card) if (c.on && c.key == arpKey) c.down = false; arpKey = -1; }
    void turnArp (const AnalogSettings& s, int offset, int n)
    {
        if (held.empty()) { if (arpKey >= 0) arpLetGo(); return; }
        const double per = s.bpm / 60 / fs, at = s.playing ? s.beat + offset * per : arpClock; arpClock += n * per; const auto now = (int64_t) std::floor (at / s.arpStep + 1e-6);
        if (now != arpAt)
        {
            arpAt = now; std::array<int, 256> k {}; int size = 0; for (int o = 0; o < s.span; ++o) for (auto& h : held) if (h.key + 12 * o < 128) k[(size_t) size++] = h.key + 12 * o; std::sort (k.begin(), k.begin() + size); const int turn = s.arp == arpUpDown && size > 1 ? 2 * size - 2 : size; int i = arpCount++ % turn;
            if (s.arp == arpDown) i = size - 1 - i; else if (s.arp == arpRandom) i = std::min (size - 1, (int) (dice() * (float) size)); else if (i >= size) i = turn - i;
            if (arpKey >= 0 && ! s.mono) arpLetGo();
            arpKey = k[(size_t) i]; float touch = 0.8f; for (auto& h : held) if ((arpKey - h.key) % 12 == 0) touch = h.touch;
            if (s.unison) for (int j = 0; j < s.notes; ++j) sound (card[(size_t) j], arpKey, touch, s, false); else if (s.mono) sound (card[0], arpKey, touch, s, false); else strike (arpKey, touch, s);
        }
        else if (at / s.arpStep - (double) now > 0.55 && arpKey >= 0) { for (auto& c : card) if (c.on && c.key == arpKey) c.down = false; }
    }
    static float clip (float x) { x = std::clamp (x, -3.0f, 3.0f); const float q = x * x; return x * (27 + q) / (27 + 9 * q); }
    static float subAt (int shape, uint32_t cycle) { return shape == 0 ? (cycle & 1 ? -1.0f : 1.0f) : shape == 1 ? (cycle & 2 ? -1.0f : 1.0f) : ((cycle & 3) == 0 ? 1.0f : -1.0f); }

    // the first oscillator, bent and restarted by the second. Every jump in it is rounded over the two samples around it, so it comes out one sample late
    static float pair (Card& c, double inc, double inc2, float width, const AnalogSettings& s)
    {
        double q = c.phase2 += inc2; const bool turned = q >= 1; if (turned) q = c.phase2 -= 1;
        const float tri = (float) (q < 0.5 ? 4 * q - 1 : 3 - 4 * q); float b = 0;
        switch (s.wave2)
        {
            case secondSaw:      b = (float) (1 - 2 * q) + blep (q, inc2); break;
            case secondPulse:    { double e = q - width; if (e < 0) e += 1; b = (q < width ? 1.0f : -1.0f) + blep (q, inc2) - blep (e, inc2) - (2 * width - 1); break; }
            case secondTriangle: b = tri; break;
            default:             b = tri * (1.5f - 0.5f * tri * tri); b *= 1.0f + 0.045f * (1 - b * b); break;
        }
        if (s.cross > 0) inc = std::clamp (inc * (1 + 5.0 * s.cross * s.cross * b), 0.0, 0.45);
        const float saw = s.saw, pulse = s.pulse; float prev = c.late, now = 0; auto value = [&] (double p) { return saw * (float) (1 - 2 * p) + pulse * (p < width ? 1.0f : -1.0f); };
        auto jump = [&] (float h, double a) { const auto f = (float) std::clamp (a, 0.0, 1.0); prev += 0.5f * h * f * f; now -= 0.5f * h * (1 - f) * (1 - f); };
        auto move = [&] (double length, double after)
        {
            double p = c.phase, end = p + inc * length; if (inc <= 0) return;
            if (p < width && end >= width) jump (-2 * pulse, after + (end - width) / inc);
            if (end >= 1) { end -= 1; jump (2 * (saw + pulse), after + end / inc); if (end >= width) jump (-2 * pulse, after + (end - width) / inc); }
            c.phase = end;
        };
        if (s.sync && turned) { const double after = c.phase2 / inc2; move (1 - after, after); jump (value (0) - value (c.phase), after); c.phase = 0; move (after, 0); } else move (1, 0);
        c.late = now + value (c.phase); return prev - pulse * (2 * width - 1) + s.level2 * b;
    }

    void play (Card& c, int number, Glow& shown, float* sum, float* sumR, int n, const AnalogSettings& s, float lfoIn, float lfoUp, float dt)
    {
        const double rate = 2 * fs; const float life = s.life, slow = 1 + 0.06f * c.offTime * life;
        if (c.pitch != (float) c.key) { const float d = (float) c.key - c.pitch; c.pitch = s.glide < 0.001f || std::abs (d) < 0.003f ? (float) c.key : c.pitch + d * (1 - std::exp (-dt * 4.0f / s.glide)); }
        c.driftLeft -= dt; if (c.driftLeft <= 0) { c.driftTo = dice.both(); c.driftLeft = 0.2f + 0.9f * dice(); } c.drift += (c.driftTo - c.drift) * std::min (1.0f, dt * 1.5f);
        const int pile = s.wide ? (s.unison ? s.notes : s.stack) : 1, mine = number % pile; const float side = pile > 1 ? 2 * (float) mine / (float) (pile - 1) - 1 : 0, apart = s.spread * (side + (pile > 2 ? 0.12f * c.offPitch : 0.0f));      // the outer ones lie furthest off
        const float tune = s.wide ? apart + (c.offPitch * 1.8f + c.drift * 1.4f) * life : s.unison ? c.offPitch * 14 * life : s.mono ? c.drift * 5 * life : (c.offPitch * 1.5f + c.drift * 1.2f) * life;           // cents
        const double hz = keyHz ((double) c.pitch + 12 * s.octave + bendNow + (tune + lfoIn * (s.vibrato + 45 * wheelNow)) / 100), inc = std::min (0.45, hz / rate * (s.two ? std::exp2 (s.pitchEnvelope * c.env / 12.0) : 1.0));
        const double inc2 = std::min (0.45, s.octave2 <= -3 ? std::exp2 (((double) c.pitch - 60) / 24) * 5 / rate : hz / rate * std::exp2 (s.octave2 - s.octave + (s.fine + 1.5 * c.offWidth * life - 1.6 * apart) / 1200.0));

        // the envelope: a capacitor filling towards more than it is allowed to hold, then draining to the sustain
        const bool down = c.down || c.waiting; const float was = c.env;
        auto follow = [&] (float& e, bool& rising, float a, float d, float hold, float r)
        {
            if (down && rising) { const float tau = std::max (0.0008f, a * slow) / 1.25f; e += (1.4f - e) * (1 - std::exp (-dt / tau)); if (e >= 1) { e = 1; rising = false; } }
            else { const float aim = down ? hold : 0.0f, tau = std::max (0.002f, (down ? d : r) * slow) / 4.6f; e = aim + (e - aim) * std::exp (-dt / tau); if (! down) rising = false; }
        };
        if (s.two) { follow (c.env, c.rising, s.fAttack, s.fDecay, s.fSustain, s.fRelease); follow (c.env2, c.rising2, s.attack, s.decay, s.sustain, s.release); } else { follow (c.env, c.rising, s.attack, s.decay, s.sustain, s.release); c.env2 = c.env; }
        const float loud = (s.gate ? (down ? 1.0f : 0.0f) : c.env2) * (1 - s.touch * 0.75f * (1 - c.touch)) * (1 + 0.06f * c.offGain * life), from = c.amp; c.amp += (loud - c.amp) * (1 - std::exp (-dt / 0.0007f));

        const float octaves = 9.0f * s.envelope * 0.5f * (was + c.env) + 3.5f * s.lfoFilter * lfoIn + s.follow * ((float) c.pitch + bendNow - 60) / 12 + s.touch * 2.2f * (c.touch - 0.75f) + 1.6f * pressNow + 0.22f * c.offCut * life + 0.05f * c.drift * life;
        const float cut = std::clamp (s.cutoff * std::exp2 (octaves), 12.0f, (float) (fs * 0.44)), goal = (float) std::tan (pi * cut / rate); if (c.fresh) { c.g = goal; c.fresh = false; } const float k = 4.25f * s.resonance * (2 - s.resonance) * (1 - 0.02f * std::abs (c.offCut) * life), makeup = 1 + (s.mono ? 0.42f : 0.30f) * k;
        const float width = std::clamp (s.width + s.pwm * (s.pwmFrom == 0 ? 0.0f : (s.pwmFrom == 1 ? lfoUp : c.env) * (0.95f - s.width)) + 0.006f * c.offWidth * life, 0.5f, 0.965f);
        const float dg = (goal - c.g) / (float) n, da = (c.amp - from) / (float) n, share = (s.unison ? 1.03f / std::sqrt ((float) s.notes) : s.stack > 1 ? 1.03f / std::sqrt ((float) s.stack) : 1.0f) * (s.two ? 0.27f : 0.34f), keep = 1 - (float) (2 * pi * 8 / rate); float a = from;
        const bool useSaw = s.saw > 0.001f, usePulse = s.pulse > 0.001f, useSub = s.sub > 0.001f; const float hiss = s.noise * 0.9f, hissCut = (float) (1 - std::exp (-2 * pi * 9000 / rate));
        static constexpr float seats[8] { -0.7f, 0.7f, -0.35f, 0.35f, -1, 1, -0.12f, 0.12f }; const float seat = s.places * (pile > 1 ? (mine % 2 ? 1.0f : -1.0f) * (1 - 0.7f * (float) (mine / 2) / (float) (pile / 2)) : seats[number % 8]), toL = s.wide ? std::sqrt (1 - seat) : 1.0f, toR = std::sqrt (1 + seat);
        const bool open = s.gentle && s.open; const float damping = 1.9f - 1.82f * s.resonance;
        for (int i = 0; i < n; ++i)
        {
            float x = 0;
            if (s.two) x = pair (c, inc, inc2, width, s);
            else
            {
            c.phase += inc; if (c.phase >= 1) { c.phase -= 1; ++c.cycle; } const double t = c.phase; const float edge = blep (t, inc);
            if (useSaw) x += s.saw * ((float) (1 - 2 * t) + edge);
            if (usePulse) { double q = t - width; if (q < 0) q += 1; x += s.pulse * ((t < width ? 1.0f : -1.0f) + edge - blep (q, inc) - (2 * width - 1)); }
            if (useSub) { const float now = subAt (s.subShape, c.cycle); float jump = 0; if (edge != 0) jump = t < 0.5 ? now - subAt (s.subShape, c.cycle - 1) : subAt (s.subShape, c.cycle + 1) - now; x += s.sub * (now + 0.5f * jump * edge + (s.subShape == 2 ? 0.5f : 0.0f)); }
            }
            if (hiss > 0) { c.noise += hissCut * (dice.both() * 1.6f - c.noise); x += hiss * c.noise; }
            c.g += dg; a += da; const float g = c.g, h = 1 / (1 + g), G = g * h, G2 = G * G; auto& z = c.s;
            if (open)
            {   // two stages with the resonance around the first of them, which gives way when it is driven. The bass stays whatever the resonance does
                const float v = x * 0.55f + 1e-9f, hi = (v - (damping + g) * z[0] - z[1]) / (1 + g * (g + damping)), mid = g * hi + z[0], lo = g * mid + z[1]; z[0] = 1.6f * clip ((g * hi + mid) * 0.625f); z[1] = g * mid + lo;
                c.dc = keep * c.dc + (1 - keep) * lo; const float y = (lo - c.dc) * a * share * 1.6f; sum[i] += y * toL; sumR[i] += y * toR; continue;
            }
            // four stages, solved together, with the feedback leaning into its limiter as it starts to sing
            const float S = h * (G2 * G * z[0] + G2 * z[1] + G * z[2] + z[3]), in = x * 0.55f * makeup; float u = (in - k * S) / (1 + k * G2 * G2); u = clip (u) + 1e-9f;
            float half = 0; for (size_t j = 0; j < 4; ++j) { auto& q = z[j]; const float v = (u - q) * G, y = v + q; q = y + v; u = y; if (j == 1) half = y; }
            if (s.gentle) u = half;
            c.dc = keep * c.dc + (1 - keep) * u; const float y = (u - c.dc) * a * share * 1.6f; sum[i] += y * toL; if (s.wide) sumR[i] += y * toR;
        }
        c.g = goal; shown.hz.store ((float) hz, std::memory_order_relaxed); shown.cutoff.store (cut, std::memory_order_relaxed);
        if (! down && c.amp < 2e-5f && c.env2 < 1e-3f) { c.on = false; c.amp = 0; c.env = c.env2 = 0; c.s = {}; shown.level.store (0, std::memory_order_relaxed); } else shown.level.store (c.amp, std::memory_order_relaxed);
    }

    float bassCut (float x, int how, size_t c)            // 47 k into 15 n and 4.7 n, as on the 1984 board; the first position lifts the bass instead
    {
        const float f = how == 2 ? 225.75f : how == 3 ? 720.5f : 110.0f; if (how == 1) { hp[c] += (float) (2 * pi * 110 / fs) * (x - hp[c]); return x; }
        hp[c] += (1 - std::exp (-2 * (float) pi * f / (float) fs)) * (x - hp[c]); return how == 0 ? x + 0.9f * hp[c] : x - hp[c];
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

    Halver down, down2;
    double fs = 48000; std::array<Card, (size_t) cards> card; std::vector<Held> held = [] { std::vector<Held> v; v.reserve (128); return v; }(); std::vector<int> letGo = [] { std::vector<int> v; v.reserve (256); return v; }();
    uint64_t count = 0; int next = 0, lastKey = -1, arpKey = -1, arpCount = 0, at = 0; int64_t arpAt = -1; double arpClock = 0; bool pedal = false;
    float bend = 0, wheel = 0, pressure = 0, bendNow = 0, wheelNow = 0, pressNow = 0, lfo = 0, lfoNow = 0, random = 0, sinceFirst = 0, sweep = 0, mixNow = 0, swingNow = 1.85f; std::vector<float> line[1]; std::array<std::array<float, 2>, 2> wetLow {}; std::array<float, 2> hp {}; Dice dice; Output out;
};
}
