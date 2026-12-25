#pragma once
// The Solstice '77: two complete synthesizers under every key, after the big Japanese stage instrument of 1976. Each half has a saw, a square, noise, a high pass
// and a low pass filter that ring, and a pure sine that joins after the filters. Every key feels touch and pressure by itself. Plain C++, no framework.
#include "Output.h"
#include <cstring>

namespace synthorium
{
enum SubShape { subSine, subFalling, subRising, subSquare, subRandom };
struct DuoHalf
{
    int feet = 1; float saw = 1, square = 0, noise = 0, sine = 0, width = 0.5f, motion = 0, motionSpeed = 1;                    // feet: 16, 8, 5 1/3, 4, 2 2/3, 2
    float high = 20, highRing = 0, low = 3000, lowRing = 0, start = 0, peak = 0, fRise = 0.01f, fFall = 0.4f, fLetGo = 0.3f;      // start and peak: octaves below and above the low pass's own place
    float rise = 0.005f, fall = 0.5f, hold = 0.8f, letGo = 0.3f, level = 1;
};
struct DuoSettings : Finish
{
    std::array<DuoHalf, 2> half; bool unison = false; int shape = subSine;
    float mix = 0.5f, detune = 0, bright = 0, ring = 0, speed = 5, toPitch = 0, toFilter = 0, toLoud = 0;                         // bright in octaves, toPitch in cents
    float ringSpeed = 100, ringDepth = 0, ringRise = 0.01f, ringFall = 1, touchBright = 0.4f, touchLoud = 0.4f, pressBright = 0.4f, pressVibrato = 0.2f, scoop = 0, glide = 0, life = 0.4f;
};

class Duo
{
public:
    static constexpr int cards = 8, step = 16;
    std::array<Glow, (size_t) cards> glow;

    void prepare (double rate) { fs = rate; out.prepare (rate); Dice maker { 0x1977u }; for (auto& c : card) for (auto& h : c.half) { h.offPitch = maker.both(); h.offCut = maker.both(); h.offTime = maker.both(); h.offWidth = maker.both(); } panic(); }
    void panic() { for (auto& c : card) { c.on = c.down = c.waiting = false; c.press = 0; for (auto& h : c.half) h.quiet(); } for (auto& g : glow) g.level = 0; held.clear(); letGo.clear(); pedal = false; down.clear(); out.clear(); lastKey = -1; ringEnv = 0; }
    void setPedal (bool d) { pedal = d; if (! d) { for (auto& c : card) if (c.waiting) { c.waiting = false; c.down = false; } for (int k : letGo) drop (k); if (! letGo.empty() && held.empty()) for (auto& c : card) c.down = false; letGo.clear(); } }
    void setBend (float semis) { bend = semis; }
    void setWheel (float w) { wheel = w; }
    void setPressure (float p) { for (auto& c : card) c.pressTo = p; pressure = p; }
    void setKeyPressure (int key, float p) { for (auto& c : card) if (c.on && c.key == key) c.pressTo = p; }
    int sounding() const { int n = 0; for (auto& c : card) n += c.on; return n; }

    void noteOn (int key, float touch, const DuoSettings& s)
    {
        if (held.empty()) ringTime = 0;
        letGo.erase (std::remove (letGo.begin(), letGo.end(), key), letGo.end()); drop (key); if (held.size() < 64) held.push_back ({ key, touch });
        if (s.unison) { for (auto& c : card) sound (c, key, touch, s); return; }
        Card* pick = nullptr; for (auto& c : card) if (c.on && c.key == key) pick = &c;
        if (pick == nullptr) for (int i = 0; i < cards; ++i) { auto& c = card[(size_t) ((next + i) % cards)]; if (! c.on) { pick = &c; next = (next + i + 1) % cards; break; } }
        if (pick == nullptr) for (auto& c : card) if (pick == nullptr || (pick->down && ! c.down) || (pick->down == c.down && c.born < pick->born)) pick = &c;
        sound (*pick, key, touch, s); lastKey = key;
    }
    void noteOff (int key, const DuoSettings& s)
    {
        if (s.unison) { if (pedal) { letGo.push_back (key); return; } drop (key); if (held.empty()) { for (auto& c : card) c.down = false; } else if (card[0].key == key) for (auto& c : card) c.key = held.back().key; return; }
        drop (key); for (auto& c : card) if (c.on && c.down && c.key == key) { if (pedal) c.waiting = true; else c.down = false; }
    }

    void render (float* left, float* right, int total, const DuoSettings& s)
    {
        for (int done = 0; done < total;)
        {
            const int n = std::min (step, total - done); std::array<float, (size_t) step * 2> sum {}; const float dt = (float) n / (float) fs;
            wheelNow += (wheel - wheelNow) * 0.02f; bendNow += (bend - bendNow) * 0.08f; ringTime += dt;
            sub += s.speed * dt; if (sub >= 1) { sub -= std::floor (sub); random = dice.both(); }
            const float wave = s.shape == subSine ? std::sin (2 * (float) pi * sub) : s.shape == subFalling ? 1 - 2 * sub : s.shape == subRising ? 2 * sub - 1 : s.shape == subSquare ? (sub < 0.5f ? 1.0f : -1.0f) : random; subNow += (wave - subNow) * (s.shape == subSine ? 1.0f : std::min (1.0f, dt * 900));
            for (size_t i = 0; i < card.size(); ++i) if (card[i].on) play (card[i], glow[i], sum.data(), 2 * n, s, dt);
            // the ring modulator: once for all keys, and with an envelope of its own that lets both its depth and its speed swell and fall
            const float want = ringTime < s.ringRise ? ringTime / std::max (0.001f, s.ringRise) : std::exp (-(ringTime - s.ringRise) * 3 / std::max (0.01f, s.ringFall)), was = ringEnv; ringEnv += (want - ringEnv) * std::min (1.0f, dt * 300);
            float l[step], r[step]; const double turn = std::min (0.45, s.ringSpeed * (0.35 + 0.65 * ringEnv) / fs);
            for (int i = 0; i < n; ++i)
            {
                float y = down (sum[(size_t) (2 * i)], sum[(size_t) (2 * i + 1)]);
                if (s.ringDepth > 0.001f) { ring += turn; if (ring >= 1) ring -= 1; const float d = s.ringDepth * (was + (ringEnv - was) * (float) i / (float) n); y *= 1 - d + 1.4f * d * (float) std::sin (2 * pi * ring); }
                l[i] = r[i] = y;
            }
            out.run (l, r, n, s); std::memcpy (left + done, l, sizeof (float) * (size_t) n); std::memcpy (right + done, r, sizeof (float) * (size_t) n); done += n;
        }
    }

private:
    struct Two                                                      // a filter of two poles
    {
        float a = 0, b = 0, g = 0.01f;
        void run (float x, float k, float& lowOut, float& highOut) { k += 0.35f * a * a; const float h = (x - (g + k) * a - b) / (1 + g * (g + k)), v = g * h, m = v + a; a = m + v; const float w = g * m, l = w + b; b = l + w; lowOut = l; highOut = h; }
    };
    struct Half
    {
        float env = 0, amp = 0, loud = 0, offPitch = 0, offCut = 0, offTime = 0, offWidth = 0, noise = 0, dc = 0, motion = 0; bool fRising = false, rising = false, fresh = true; double phase = 0, sine = 0; Two high, low;
        void quiet() { amp = loud = 0; high = {}; low = {}; dc = 0; fresh = true; }
    };
    struct Card { bool on = false, down = false, waiting = false; int key = 60; uint64_t born = 0; float touch = 0.8f, pitch = 60, press = 0, pressTo = 0, scoop = 0, drift = 0, driftTo = 0, driftLeft = 0; std::array<Half, 2> half; };
    struct Held { int key; float touch; };

    void drop (int key) { held.erase (std::remove_if (held.begin(), held.end(), [key] (auto& h) { return h.key == key; }), held.end()); }
    void sound (Card& c, int key, float touch, const DuoSettings& s)
    {
        c.pitch = s.glide > 0.001f && lastKey >= 0 ? (c.on || s.unison ? c.pitch : (float) lastKey) : (float) key; c.key = key; if (s.unison) lastKey = key; c.touch = touch; c.pressTo = pressure; c.scoop = s.scoop; c.born = ++count;
        for (size_t i = 0; i < 2; ++i) { auto& h = c.half[i]; if (! c.on) { h.quiet(); h.phase = dice(); h.sine = 0; h.motion = dice(); h.env = -s.half[i].start; } h.rising = h.fRising = true; }
        c.on = c.down = true; c.waiting = false;
    }

    void play (Card& c, Glow& shown, float* sum, int n, const DuoSettings& s, float dt)
    {
        const double rate = 2 * fs; const bool down1 = c.down || c.waiting; const float life = s.life;
        if (c.pitch != (float) c.key) { const float d = (float) c.key - c.pitch; c.pitch = s.glide < 0.001f || std::abs (d) < 0.003f ? (float) c.key : c.pitch + d * (1 - std::exp (-dt * 4.0f / s.glide)); }
        c.press += (c.pressTo - c.press) * std::min (1.0f, dt * 25); c.scoop *= std::exp (-dt / 0.055f); c.driftLeft -= dt; if (c.driftLeft <= 0) { c.driftTo = dice.both(); c.driftLeft = 0.2f + 0.9f * dice(); } c.drift += (c.driftTo - c.drift) * std::min (1.0f, dt * 1.5f);
        const float vib = subNow * (s.toPitch + 50 * wheelNow + 60 * s.pressVibrato * c.press); float glowCut = 0, glowAmp = 0; double glowHz = 0; bool alive = false;
        for (size_t i = 0; i < 2; ++i)
        {
            const auto& q = s.half[i]; auto& h = c.half[i]; const float slow = 1 + 0.06f * h.offTime * life, share = std::min (1.0f, 2 * (i == 0 ? 1 - s.mix : s.mix)) * q.level;
            static constexpr double feet[] { 0.5, 1, 1.5, 2, 3, 4 };
            const float cents = (s.unison ? 11.0f : 1.8f) * h.offPitch * life + 1.4f * c.drift * life + (i == 1 ? s.detune : 0.0f) + vib - 100 * c.scoop; const double hz = keyHz ((double) c.pitch + bendNow + cents / 100) * feet[q.feet], inc = std::min (0.45, hz / rate), pure = std::min (0.45, hz / rate);

            // the filter's envelope starts below its place, climbs above it, falls back to it, and drops to where it began when the key is let go
            const float was = h.env; if (down1 && h.fRising) { const float aim = q.peak + 0.15f * (q.peak + q.start) + 0.01f; h.env += (aim - h.env) * (1 - std::exp (-dt * 2.0f / std::max (0.001f, q.fRise * slow))); if (h.env >= q.peak) { h.env = q.peak; h.fRising = false; } }
            else { const float aim = down1 ? 0.0f : -q.start; h.env = aim + (h.env - aim) * std::exp (-dt * 4.6f / std::max (0.004f, (down1 ? q.fFall : q.fLetGo) * slow)); if (! down1) h.fRising = false; }
            if (down1 && h.rising) { h.loud += (1.4f - h.loud) * (1 - std::exp (-dt * 1.25f / std::max (0.0008f, q.rise * slow))); if (h.loud >= 1) { h.loud = 1; h.rising = false; } }
            else { const float aim = down1 ? q.hold : 0.0f; h.loud = aim + (h.loud - aim) * std::exp (-dt * 4.6f / std::max (0.002f, (down1 ? q.fall : q.letGo) * slow)); if (! down1) h.rising = false; }
            alive |= down1 || h.loud > 1e-3f || h.amp > 2e-5f;

            const float goalAmp = h.loud * share * (1 - s.touchLoud * 0.85f * (1 - c.touch)) * (1 + 0.5f * s.pressBright * c.press) * (1 - s.toLoud * 0.5f * (1 - subNow)), from = h.amp; h.amp += (goalAmp - h.amp) * (1 - std::exp (-dt / 0.0007f));
            const float move = s.bright + s.touchBright * 3.2f * (c.touch - 0.75f) + 2.4f * s.pressBright * c.press + 0.18f * h.offCut * life + 3 * s.toFilter * subNow, key = 0.5f * (c.pitch - 60) / 12;
            const float lowHz = std::clamp (q.low * std::exp2 (0.5f * (was + h.env) + move + key), 25.0f, (float) (fs * 0.44)), highHz = std::clamp (q.high * std::exp2 (key), 8.0f, (float) (fs * 0.3)); const bool useHigh = q.high > 24;
            const float gl = (float) std::tan (pi * lowHz / rate), gh = (float) std::tan (pi * highHz / rate); if (h.fresh) { h.low.g = gl; h.high.g = gh; h.fresh = false; } const float dl = (gl - h.low.g) / (float) n, dh = (gh - h.high.g) / (float) n, da = (h.amp - from) / (float) n;
            const float kl = 1.9f - 1.76f * std::min (1.0f, q.lowRing + s.ring), kh = 1.9f - 1.76f * std::min (1.0f, q.highRing + 0.5f * s.ring);
            h.motion += q.motionSpeed * dt; h.motion -= std::floor (h.motion); const float width = std::clamp (q.width + q.motion * 0.42f * (1 - std::abs (2 * h.motion - 1)) + 0.006f * h.offWidth * life, 0.5f, 0.95f);
            const float saw = q.saw * 0.5f, square = q.square * 0.5f, hiss = q.noise * 0.6f, sine = q.sine * 0.55f, hissCut = (float) (1 - std::exp (-2 * pi * 9000 / rate)), keep = (float) (2 * pi * 8 / rate); float a = from; const bool pulse = square > 0.001f;
            if (share < 1e-4f && h.amp < 1e-5f) continue;
            for (int j = 0; j < n; ++j)
            {
                h.phase += inc; if (h.phase >= 1) h.phase -= 1; const double t = h.phase; const float edge = blep (t, inc); float x = saw * ((float) (1 - 2 * t) + edge);
                if (pulse) { double e = t - width; if (e < 0) e += 1; x += square * ((t < width ? 1.0f : -1.0f) + edge - blep (e, inc) - (2 * width - 1)); }
                if (hiss > 0) { h.noise += hissCut * (dice.both() * 1.6f - h.noise); x += hiss * h.noise; }
                a += da; float lo, hi; if (useHigh) { h.high.g += dh; h.high.run (x, kh, lo, hi); x = hi; } h.low.g += dl; h.low.run (x, kl, lo, hi);
                if (sine > 0) { h.sine += pure; if (h.sine >= 1) h.sine -= 1; lo += sine * round (h.sine); } h.dc += keep * (lo - h.dc); sum[j] += (lo - h.dc) * a * 0.36f;
            }
            if (h.amp >= glowAmp) { glowAmp = h.amp; glowCut = lowHz; glowHz = hz; }
        }
        if (! alive) { c.on = false; for (auto& h : c.half) h.quiet(); glowAmp = 0; }
        shown.hz.store ((float) glowHz, std::memory_order_relaxed); shown.cutoff.store (glowCut, std::memory_order_relaxed); shown.level.store (glowAmp, std::memory_order_relaxed);
    }
    static float round (double p) { const float x = (float) (p < 0.5 ? 4 * p - 1 : 3 - 4 * p), q = x * x; return x * (1.5706268f + q * (-0.6432292f + q * 0.0727102f)); }      // a sine, exact to 0.0002

    double fs = 48000; std::array<Card, (size_t) cards> card; Halver down; Output out; Dice dice; std::vector<Held> held = [] { std::vector<Held> v; v.reserve (128); return v; }(); std::vector<int> letGo = [] { std::vector<int> v; v.reserve (256); return v; }();
    uint64_t count = 0; int next = 0, lastKey = -1; bool pedal = false; float bend = 0, wheel = 0, pressure = 0, bendNow = 0, wheelNow = 0, sub = 0, subNow = 0, random = 0, ringEnv = 0, ringTime = 0; double ring = 0;
};
}
