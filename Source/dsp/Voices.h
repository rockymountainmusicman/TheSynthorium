#pragma once
// The voices of the Constellation '82, after a digital additive synthesizer of the early 1980s that gave every note its own handful of sine and
// triangle oscillators. Each oscillator is either heard or bends the phase of a later one, and has its own loudness and pitch envelope of up to
// sixteen points, written twice: once for a soft touch and once for a hard one. The engine plays whatever lies between the two.
// No samples, and no recipes copied from the original: these were all written for The Synthorium. Plain C++, no framework.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace synthorium
{
constexpr int maxOscs = 8, maxPoints = 16;

struct Point { float ms = 0, v = 0, msHard = 0, vHard = 0; };       // v: decibels for loudness, cents for pitch
struct Env
{
    std::array<Point, maxPoints> p {}; int n = 0, sustain = -1, loop = -1;      // waits at sustain while the key is down, or goes round from there to loop
    Env& to (float ms, float v) { return to (ms, v, ms, v); }
    Env& to (float ms, float v, float msHard, float vHard) { if (n < maxPoints) p[(size_t) n++] = { ms, v, msHard, vHard }; return *this; }
    Env& hold() { sustain = n - 1; return *this; }
    Env& round (int from) { sustain = n - 1; loop = from; return *this; }
};
struct Osc
{
    float ratio = 1, hz = 0;                        // times the key's frequency, plus a fixed amount
    float soft = 1, hard = 1;                       // how loud; for one that bends another, how far in radians
    float slope = 0;                                // decibels per octave up the keyboard, from middle C
    float keyTime = 0;                              // 1: twice as short an octave up
    float fall = 180;                               // milliseconds to -60 dB after the key is let go
    float side = 0; bool triangle = false; int into = -1;       // into: the oscillator it bends, or -1 to be heard
    Env level, pitch;
    Osc& bends (int o) { into = o; return *this; }
    Osc& tri() { triangle = true; return *this; }
    Osc& off (float h) { hz = h; return *this; }
    Osc& tilt (float d) { slope = d; return *this; }
    Osc& keyed (float k) { keyTime = k; return *this; }
    Osc& falls (float ms) { fall = ms; return *this; }
    Osc& at (float s) { side = s; return *this; }
    Osc& glides (const Env& e) { pitch = e; return *this; }
};
struct Voice
{
    const char *family, *name, *about; float trim = 0;              // decibels, so that all are equally loud
    float vibSpeed = 5.2f, vibDepth = 0, vibDelay = 0.4f, chorus = 0, room = 20;
    std::vector<Osc> oscs {};
    Osc& add (float ratio, float soft, float hard, const Env& e) { oscs.push_back ({}); auto& o = oscs.back(); o.ratio = ratio; o.soft = soft; o.hard = hard; o.level = e; return o; }
};

// ---------------------------------------------------------------- envelope shapes. Times are milliseconds
inline Env strike (float t60, float attack = 1)                    { return Env().to (attack, 0).to (t60 * 0.9f, -60, t60, -60).to (t60 * 0.3f, -90); }
inline Env strikeTwo (float quick, float drop, float t60, float attack = 1) { return Env().to (attack, 0).to (quick, -drop).to (t60, -60).to (t60 * 0.3f, -90); }     // a bright start, then a long ring
inline Env held (float attack, float decay = 200, float level = -2)  { return Env().to (attack * 1.5f, 0, attack, 0).to (decay, level).hold(); }
inline Env swell (float attack, float level = 0)                   { return Env().to (attack * 0.4f, -10).to (attack * 0.6f, level).hold(); }
inline Env burst (float t, float attack = 1)                       { return Env().to (attack, 0).to (t, -60).to (20, -90); }
inline Env scoop (float cents, float ms)                           { return Env().to (0, cents).to (ms, 0).hold(); }

inline const std::vector<Voice>& voices()
{
    static const std::vector<Voice> all = []
    {
        std::vector<Voice> v; v.reserve (40);
        auto make = [&] (const char* family, const char* name, const char* about) -> Voice& { v.push_back ({ family, name, about }); return v.back(); };

        // ---- struck and plucked keys
        { auto& x = make ("Keys", "Crystal Piano", "Eight partials, each fading in its own time"); x.room = 24;
          static constexpr float at[8] { 1, 2.001f, 3.004f, 4.009f, 5.017f, 6.03f, 8.07f, 10.15f }, soft[8] { 1, .42f, .2f, .10f, .05f, .02f, .008f, .003f }, hard[8] { 1, .75f, .55f, .38f, .30f, .2f, .12f, .07f }, ring[8] { 9000, 6500, 5000, 3800, 3000, 2300, 1500, 1000 };
          for (int i = 0; i < 8; ++i) x.add (at[i], soft[i], hard[i], strikeTwo (260, 7, ring[i])).tilt (i > 3 ? -4.0f : -1.0f).keyed (0.55f).falls (240).at (i % 2 ? 0.35f : -0.35f); }
        { auto& x = make ("Keys", "Tine Parlour", "Two bent pairs: a warm body and a small bell on top"); x.chorus = 35; x.room = 22;
          x.add (1, 0.25f, 1.6f, strike (3200)).bends (1).tilt (-3).keyed (0.4f); x.add (1, 1, 1, strike (7000)).keyed (0.45f).falls (260).at (-0.3f);
          x.add (14, 0.05f, 0.95f, burst (900)).bends (3).tilt (-5).keyed (0.4f); x.add (1, 0.5f, 0.6f, strike (4200)).off (0.35f).keyed (0.45f).falls (260).at (0.3f);
          x.add (2, 0.06f, 0.14f, strike (2600)).keyed (0.4f); }
        { auto& x = make ("Keys", "Saloon Upright", "Three strings to a note, not quite in tune"); x.room = 16;
          for (int i = 0; i < 3; ++i) { const float d = (float) (i - 1) * 0.55f; x.add (1, 0.5f, 2.1f, strikeTwo (180, 8, 2600)).bends (2 * i + 1).tilt (-4).keyed (0.5f).off (d * 0.5f); x.add (i == 2 ? 2 : 1, i == 2 ? 0.35f : 0.8f, i == 2 ? 0.5f : 0.8f, strikeTwo (320, 6, 5200)).off (d).keyed (0.6f).falls (170).at ((float) (i - 1) * 0.5f); }
          x.add (7.3f, 0.3f, 1.4f, burst (70)).bends (7); x.add (3.1f, 0.05f, 0.22f, burst (110)); }
        { auto& x = make ("Keys", "Clavecin", "A quill and a wire, the same at any touch"); x.room = 26;
          x.add (3, 1.7f, 2.0f, strike (1700)).bends (1).tilt (-2).keyed (0.4f); x.add (1, 0.7f, 0.8f, strike (3600)).keyed (0.5f).falls (90).at (-0.3f);
          x.add (2, 1.9f, 2.4f, strike (1500)).bends (3).tilt (-3).keyed (0.4f); x.add (4, 0.4f, 0.55f, strike (2100)).keyed (0.5f).falls (70).at (0.3f);
          x.add (2.003f, 0.3f, 0.35f, strike (2800)).tri().keyed (0.5f).falls (90); x.add (9.4f, 0.10f, 0.2f, burst (45)); }

        // ---- mallets and bells
        { auto& x = make ("Bells and Mallets", "Nightclub Vibes", "Aluminium bars under felt, with the motor running"); x.vibSpeed = 5.6f; x.vibDepth = 4; x.vibDelay = 0; x.room = 34;
          x.add (1, 1, 1, strike (7500, 2)).keyed (0.5f).falls (600); x.add (4.0f, 0.06f, 0.34f, strike (1900)).keyed (0.5f).falls (400).at (0.4f); x.add (10.2f, 0.01f, 0.16f, burst (420)).keyed (0.4f).at (-0.4f); x.add (1, 0.3f, 0.35f, strike (6000, 2)).off (0.7f).keyed (0.5f).falls (600).at (-0.3f); }
        { auto& x = make ("Bells and Mallets", "Rosewood", "A marimba: short, round and hollow"); x.room = 28;
          x.add (1, 1, 1, strike (1250, 2)).keyed (0.8f).falls (500); x.add (3.93f, 0.10f, 0.42f, burst (360)).keyed (0.7f).at (0.3f); x.add (9.6f, 0.02f, 0.2f, burst (90)).keyed (0.5f).at (-0.3f); x.add (0.5f, 0.12f, 0.12f, strike (500, 3)).keyed (0.8f); x.add (5.2f, 0.4f, 1.6f, burst (26)).bends (5); x.add (2.4f, 0.05f, 0.2f, burst (40)); }
        { auto& x = make ("Bells and Mallets", "Rolling Mallets", "Hold a key and the mallets go on rolling, faster when played harder"); x.room = 34;
          auto roll = [] (float d, float fall) { return Env().to (2, -d).to (105, -d - fall, 62, -d - fall).to (2, -d - 1).to (112, -d - fall, 68, -d - fall).round (0); };
          x.add (1, 1, 1, roll (0, 13)).falls (700); x.add (3.93f, 0.1f, 0.4f, roll (0, 30)).falls (260).at (0.4f); x.add (9.6f, 0.02f, 0.15f, roll (0, 44)).falls (90).at (-0.4f); x.add (2.0f, 0.12f, 0.2f, roll (0, 20)).falls (400); }
        { auto& x = make ("Bells and Mallets", "Sugar Celesta", "Small steel plates over wooden boxes"); x.room = 32;
          x.add (1, 1, 1, strike (4200)).keyed (0.5f).falls (420); x.add (2, 0.12f, 0.3f, strike (2100)).keyed (0.5f).falls (300).at (0.35f); x.add (5.42f, 0.03f, 0.2f, burst (700)).keyed (0.5f).at (-0.35f); x.add (8.9f, 0.01f, 0.12f, burst (240)).keyed (0.4f).at (0.5f); x.add (1, 0.25f, 0.25f, strike (3600)).off (0.9f).keyed (0.5f).falls (420).at (-0.4f); }
        { auto& x = make ("Bells and Mallets", "Observatory Bell", "Hum, prime, minor third, fifth and octave, as in a cast bell"); x.room = 48;
          static constexpr float at[8] { 0.5f, 1, 1.19f, 1.506f, 2, 2.51f, 3.01f, 4.17f }, soft[8] { .45f, .7f, .5f, .18f, .5f, .08f, .06f, .03f }, hard[8] { .5f, .8f, .75f, .4f, 1, .4f, .32f, .3f }, ring[8] { 16000, 9000, 7500, 4500, 5200, 2600, 1900, 1100 };
          for (int i = 0; i < 8; ++i) x.add (at[i], soft[i], hard[i], strike (ring[i], i == 0 ? 60.0f : 1.0f)).off (0.12f * (float) i).keyed (0.4f).falls (2600).at ((float) (i % 3 - 1) * 0.45f); }
        { auto& x = make ("Bells and Mallets", "Bronze Court", "Paired gongs, one tuned a little sharp so that they beat"); x.room = 36;
          x.add (1, 1, 1, strike (5200)).keyed (0.35f).falls (900).at (-0.6f); x.add (1, 0.9f, 0.9f, strike (5000)).off (5.6f).keyed (0.35f).falls (900).at (0.6f);
          x.add (2.76f, 0.5f, 2.4f, strike (1300)).bends (3).tilt (-4); x.add (2.01f, 0.28f, 0.55f, strike (2400)).keyed (0.4f).falls (700); x.add (5.4f, 0.03f, 0.26f, burst (420)).keyed (0.4f).at (-0.3f); x.add (3.02f, 0.10f, 0.22f, strike (1500)).off (4).falls (500).at (0.3f); }

        // ---- strings
        auto fiddles = [] (Voice& x, float attack, float softBite, float hardBite, float fall)
        {   // four players: each a bent pair with its own tuning, bow and place on the stage
            for (int i = 0; i < 4; ++i)
            {
                const float d = (float) (i * 2 - 3); const float a = attack * (1 + 0.16f * (float) i);
                x.add (1, softBite, hardBite, Env().to (a * 0.7f, -5).to (a, 0).to (900, -2).hold()).bends (2 * i + 1).off (d * 0.13f).tilt (-3.2f).falls (fall);
                x.add (i == 3 ? 2.0f : 1.0f, i == 3 ? 0.4f : 0.75f, i == 3 ? 0.55f : 0.75f, swell (a)).off (d * 0.42f).at (d / 3.6f).falls (fall);
            }
        };
        { auto& x = make ("Strings", "Silver Strings", "Four players, each with a tuning of their own"); fiddles (x, 130, 1.0f, 2.0f, 520); x.vibDepth = 7; x.vibSpeed = 5.4f; x.chorus = 40; x.room = 38; }
        { auto& x = make ("Strings", "Slow Curtain", "The same section, rising slowly from nothing"); fiddles (x, 1100, 0.55f, 1.35f, 1800); x.vibDepth = 6; x.vibDelay = 1.0f; x.chorus = 55; x.room = 52; }
        { auto& x = make ("Strings", "Lone Cello", "One bow that bites a little as it catches"); x.vibDepth = 15; x.vibSpeed = 5.3f; x.vibDelay = 0.45f; x.room = 32;
          x.add (1, 1.1f, 2.2f, Env().to (50, 1).to (120, -2).to (700, 0).hold()).bends (1).tilt (-3); x.add (1, 1, 1, held (90, 300, -1)).falls (200).glides (scoop (-22, 90));
          x.add (1, 1.4f, 2.6f, held (70, 250, -2)).bends (3).tilt (-4); x.add (3, 0.22f, 0.42f, held (80, 300, -2)).tilt (-2).falls (160).at (0.2f);
          x.add (2, 0.8f, 1.5f, held (60, 200, -2)).bends (5).tilt (-4); x.add (6, 0.06f, 0.2f, held (60, 200, -3)).tilt (-4).falls (130).at (-0.2f); x.add (11.3f, 2.5f, 3.5f, burst (90)).bends (7); x.add (5.7f, 0.03f, 0.12f, burst (110)); }

        // ---- wind
        { auto& x = make ("Brass and Wind", "Hunting Horn", "Dark and round, opening up as you play harder"); x.vibDepth = 3; x.room = 36;
          x.add (1, 0.35f, 1.7f, Env().to (80, -1, 45, 0).to (220, -4).hold()).bends (1).tilt (-3.5f); x.add (1, 1, 1, held (70, 250, -1)).falls (190).glides (scoop (-35, 60)); x.add (1, 0.3f, 1.4f, held (110, 300, -3)).bends (3).tilt (-3); x.add (1, 0.6f, 0.6f, held (90, 300, -1)).off (0.6f).falls (210).at (0.3f); x.add (2, 0.10f, 0.22f, held (100, 300, -2)).falls (170).at (-0.3f); }
        { auto& x = make ("Brass and Wind", "Big Band Brass", "A whole row of trumpets and trombones standing up"); x.vibDepth = 4; x.vibSpeed = 5.6f; x.room = 26; x.chorus = 15;
          for (int i = 0; i < 4; ++i) { const float d = (float) (i * 2 - 3); x.add (1, 0.9f, 3.3f, Env().to (55, -3, 26, 0).to (150, -3).to (500, -4).hold()).bends (2 * i + 1).tilt (-4).off (d * 0.1f).falls (150); x.add (i == 2 ? 2.0f : i == 3 ? 0.5f : 1.0f, 0.7f, 0.7f, held (28 + (float) i * 6, 200, -2)).off (d * 0.35f).at (d / 4).falls (150).glides (scoop (-30.0f - (float) i * 12, 55)); } }
        { auto& x = make ("Brass and Wind", "Straight Mute", "A trumpet with its mute in: thin and nasal"); x.vibDepth = 10; x.vibSpeed = 5.8f; x.vibDelay = 0.35f; x.room = 24;
          x.add (1, 0.4f, 0.55f, held (30, 200, -4)).falls (110); x.add (1, 1.5f, 2.6f, held (28, 160, -3)).bends (2).tilt (-4); x.add (4, 0.5f, 0.75f, held (28, 200, -3)).tilt (-3).falls (100).glides (scoop (-30, 45)); x.add (1, 0.9f, 1.6f, held (24, 160, -3)).bends (4).tilt (-4); x.add (7, 0.14f, 0.3f, held (24, 200, -4)).tilt (-5).falls (90); }
        { auto& x = make ("Brass and Wind", "Paper Flute", "Mostly one sine wave, and a breath of air"); x.vibDepth = 11; x.vibSpeed = 5.0f; x.vibDelay = 0.5f; x.room = 36;
          x.add (1, 1, 1, held (75, 300, -1)).falls (150).glides (scoop (-28, 70)); x.add (2, 0.16f, 0.42f, held (60, 220, -4)).tilt (-3).falls (120); x.add (3, 0.05f, 0.14f, held (60, 220, -4)).tilt (-4).falls (100); x.add (7.37f, 7, 7, held (20, 90, -3)).bends (5).off (113); x.add (3.71f, 5, 6, held (20, 90, -3)).bends (5).off (59); x.add (2.03f, 0.025f, 0.05f, Env().to (18, 7).to (110, -4).hold()).off (31).falls (110).at (0.1f); }
        { auto& x = make ("Brass and Wind", "Licorice Stick", "A clarinet: the odd partials only"); x.vibDepth = 3; x.room = 28;
          static constexpr float soft[6] { 1, .3f, .1f, .04f, .015f, .005f }, hard[6] { 1, .62f, .36f, .24f, .14f, .09f };
          for (int i = 0; i < 6; ++i) x.add ((float) (2 * i + 1), soft[i], hard[i], held (42 + 6 * (float) i, 180, -1)).tilt (-0.9f * (float) i).falls (120).glides (scoop (-14, 40)); x.add (2, 0.02f, 0.07f, held (50, 200, -2)).falls (110); x.add (4, 0.01f, 0.05f, held (50, 200, -2)).tilt (-3).falls (110); }
        { auto& x = make ("Brass and Wind", "Marble Choir", "Voices in a stone hall, singing something like ah"); x.vibDepth = 9; x.vibSpeed = 5.1f; x.vibDelay = 0.3f; x.chorus = 50; x.room = 58;
          x.add (1, 0.45f, 0.8f, swell (260)).bends (1).tilt (-2); x.add (1, 0.9f, 0.9f, swell (240)).off (-0.55f).at (-0.5f).falls (520); x.add (1, 0.6f, 1.0f, swell (300)).bends (3).tilt (-2); x.add (1, 0.8f, 0.8f, swell (280)).off (0.62f).at (0.5f).falls (560);
          x.add (1, 0.7f, 1.1f, swell (260)).bends (5).tilt (-3); x.add (3, 0.28f, 0.42f, swell (270)).tilt (-5).off (0.5f).falls (480).at (-0.2f); x.add (1, 0.6f, 0.9f, swell (330)).bends (7).tilt (-3); x.add (5, 0.05f, 0.1f, swell (300)).tilt (-7).off (-0.8f).falls (420).at (0.2f); }

        // ---- organs
        { auto& x = make ("Organs", "Chapel Pipes", "Eight ranks, and the pipes chiff as they speak"); x.room = 60;
          static constexpr float at[7] { 0.5f, 1, 2, 3, 4, 6, 8 }, amp[7] { .5f, 1, .6f, .22f, .36f, .14f, .16f };
          for (int i = 0; i < 7; ++i) x.add (at[i], amp[i], amp[i], held (70 / (1 + 0.6f * (float) i), 100, 0)).off (0.1f * (float) (i % 3 - 1)).falls (170).at ((float) (i % 3 - 1) * 0.5f).tilt (i > 4 ? -2.0f : 0.0f); x.add (5.03f, 0.12f, 0.16f, burst (60)).tilt (-3); }
        { auto& x = make ("Organs", "Picture Palace", "A theatre organ, with every tremulant flapping"); x.vibSpeed = 6.3f; x.vibDepth = 24; x.vibDelay = 0; x.room = 46; x.chorus = 20;
          x.add (1, 1, 1, held (35, 100, 0)).tri().falls (130).at (-0.4f); x.add (0.5f, 0.5f, 0.55f, held (45, 100, 0)).falls (140); x.add (2, 0.55f, 0.55f, held (30, 100, 0)).tri().off (0.5f).falls (120).at (0.4f); x.add (1, 1.3f, 1.6f, held (30, 100, 0)).bends (4).tilt (-3); x.add (1, 0.45f, 0.55f, held (35, 100, 0)).off (-0.6f).falls (120).at (0.2f); x.add (4, 0.2f, 0.25f, held (25, 100, 0)).tilt (-2).falls (110).at (-0.2f); x.add (2.67f * 1.125f, 0.0f, 0.10f, held (25, 100, 0)).tilt (-3).falls (100); }

        // ---- plucked
        { auto& x = make ("Plucked", "Pedal Harp", "Gut strings, plucked near the middle"); x.room = 40;
          static constexpr float soft[6] { 1, .5f, .16f, .05f, .03f, .01f }, hard[6] { 1, .85f, .42f, .22f, .2f, .1f }, ring[6] { 4600, 3400, 2300, 1700, 1300, 900 };
          for (int i = 0; i < 6; ++i) x.add ((float) (i + 1) * (1 + 0.0004f * (float) (i * i)), soft[i], hard[i], strike (ring[i])).tilt (-0.8f * (float) i).keyed (0.6f).falls (900).at (i % 2 ? 0.3f : -0.3f); x.add (3.4f, 0.4f, 1.5f, burst (24)).bends (7); x.add (1.7f, 0.05f, 0.16f, burst (34)); }
        { auto& x = make ("Plucked", "Upright Bass", "A finger, a thick string and a big wooden box"); x.room = 10;
          x.add (1, 0.5f, 2.0f, strikeTwo (110, 9, 1500)).bends (1).tilt (-3); x.add (1, 1, 1, strikeTwo (420, 6, 2600)).keyed (0.4f).falls (110).glides (Env().to (0, 24).to (70, 0).hold()); x.add (2, 0.25f, 0.45f, strike (1100)).keyed (0.4f).falls (90); x.add (4.7f, 0.8f, 2.2f, burst (28)).bends (4); x.add (2.3f, 0.08f, 0.3f, burst (45)); }

        // ---- out among the stars
        { auto& x = make ("Out Among the Stars", "Planetrise", "Partials come up one after another, each from its own side of the sky"); x.chorus = 45; x.room = 62; x.vibDepth = 2;
          static constexpr float at[8] { 0.5f, 1, 1.5f, 2, 3, 4, 6, 9 };
          for (int i = 0; i < 8; ++i) { const float w = 260 * (float) i; x.add (at[i], 0.7f / (1 + 0.3f * (float) i), 0.8f / (1 + 0.16f * (float) i), Env().to (30 + w, -50).to (700, 0).to (1400 + 170 * (float) i, -11).to (1200 + 130 * (float) i, -1).round (2)).off (0.25f * (float) (i % 4) - 0.35f).tilt (i > 4 ? -3.0f : 0.0f).falls (2400).at ((i % 2 ? 1.0f : -1.0f) * (0.2f + 0.11f * (float) i)); } }
        { auto& x = make ("Out Among the Stars", "Comet Tail", "A flash, and then a long tail that keeps falling"); x.chorus = 30; x.room = 58;
          x.add (3.5f, 1.2f, 4.2f, strikeTwo (500, 14, 6500)).bends (1).tilt (-3); x.add (1, 1, 1, strikeTwo (900, 7, 9000)).falls (2600).at (-0.3f); x.add (1.414f, 0.6f, 2.0f, strike (3500)).bends (3).tilt (-3); x.add (2, 0.5f, 0.6f, strikeTwo (700, 8, 7000)).off (1.3f).falls (2600).at (0.5f);
          for (int i = 0; i < 3; ++i) x.add (6 + 2 * (float) i, 0.05f, 0.18f, Env().to (40 + 130 * (float) i, 0).to (3000, -60).to (400, -90)).glides (Env().to (0, 0).to (2600, -700 - 200 * (float) i)).falls (1500).at ((float) (i - 1) * 0.8f).tilt (-3); }
        { auto& x = make ("Out Among the Stars", "Radio Ether", "Whistles and murmurs between two stations"); x.room = 50; x.chorus = 25; x.vibDepth = 5; x.vibSpeed = 0.7f; x.vibDelay = 0;
          x.add (0.501f, 1.5f, 3.5f, Env().to (900, 0).to (1700, -12).to (1300, 0).round (1)).bends (1); x.add (1, 0.8f, 0.8f, swell (500)).falls (1300).at (-0.4f); x.add (2.01f, 1, 2.6f, Env().to (600, -9).to (1100, 0).to (1900, -14).round (0)).bends (3).tilt (-2); x.add (1.5f, 0.45f, 0.5f, swell (900)).falls (1300).at (0.5f);
          x.add (6, 0.10f, 0.14f, Env().to (1500, 0).to (800, -24).to (900, -4).round (0)).glides (Env().to (0, 500).to (1700, -300).to (2100, 500).round (0)).falls (900).at (0.8f).tilt (-3); x.add (5, 0.07f, 0.12f, Env().to (2100, 0).to (900, -30).to (700, -2).round (0)).glides (Env().to (0, -400).to (2300, 350).to (1800, -400).round (0)).falls (900).at (-0.8f).tilt (-3); }
        { auto& x = make ("Out Among the Stars", "Orrery", "Brass gears: every partial ticks round at a speed of its own"); x.room = 44; x.chorus = 15;
          static constexpr float at[8] { 1, 2, 3, 4, 5, 6, 8, 10 }, turn[8] { 960, 640, 480, 720, 384, 540, 320, 430 };
          for (int i = 0; i < 8; ++i) x.add (at[i], 0.8f / (1 + 0.5f * (float) i), 0.9f / (1 + 0.22f * (float) i), Env().to (4 + 90 * (float) i, -1).to (turn[i] - 6, -34).to (6, -1).round (1)).tilt (-0.5f * (float) i).falls (700).at (0.85f * std::sin (2.1f * (float) i)); }
        // measured by the engine test, which says so when one is out by more than a decibel
        static constexpr float trims[] { -1.5f, -2.4f, -2.4f, 0.8f, -2.8f, 3.1f, 2.9f, -1.5f, -4.0f, -3.3f, -5.6f, -6.2f, -0.7f, -4.2f, -4.2f, 0.7f, -1.8f, -2.6f, -4.7f, -4.5f, -4.6f, -2.2f, -0.2f, -1.6f, -1.9f, -2.0f, 0.2f };
        for (size_t i = 0; i < v.size() && i < std::size (trims); ++i) v[i].trim = trims[i];
        return v;
    }();
    return all;
}
}
