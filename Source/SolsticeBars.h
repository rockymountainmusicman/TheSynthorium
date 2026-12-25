#pragma once
// The drawbars of the Solstice '77, in the order in which they stand: their parameters, names and what they do.
#include <vector>

namespace synthorium
{
struct Bar { const char *id, *name, *label; float lo, hi, step, def, centre; int unit, group; const char* help; };           // unit: 0 percent, 1 hertz, 2 milliseconds, 3 octaves, 4 cents
inline const std::vector<Bar>& halfBars()                                                                                 // once for each half
{
    static const std::vector<Bar> b {
        { "saw", "Saw", "Saw", 0, 100, 1, 100, 0, 0, 0, "The sawtooth: bright and full" }, { "square", "Square", "Square", 0, 100, 1, 0, 0, 0, 0, "The square wave: hollow, or thin when Width is more" },
        { "noise", "Noise", "Noise", 0, 100, 0.5f, 0, 0, 0, 0, "Wind and breath" }, { "sine", "Sine", "Sine", 0, 100, 1, 0, 0, 0, 0, "A pure tone that joins after the filters, so it stays when they close" },
        { "width", "Width", "Width", 50, 90, 0.5f, 50, 0, 0, 1, "How wide the square is" }, { "motion", "Width Motion", "Motion", 0, 100, 1, 0, 0, 0, 1, "How far the width moves by itself" }, { "mspeed", "Width Speed", "Speed", 0.1f, 10, 0.01f, 0.8f, 1, 1, 1, "How fast the width moves" },
        { "high", "High Pass", "Cutoff", 20, 4000, 0, 20, 300, 1, 2, "Takes away what lies below this" }, { "hring", "High Pass Ring", "Ring", 0, 100, 1, 0, 0, 0, 2, "Lifts the tone right at the high pass" },
        { "low", "Low Pass", "Cutoff", 40, 16000, 0, 2500, 1200, 1, 3, "How bright: lets through what lies below this" }, { "lring", "Low Pass Ring", "Ring", 0, 100, 1, 10, 0, 0, 3, "Lifts the tone right at the low pass" },
        { "start", "Filter Start", "Start", 0, 5, 0.05f, 0, 0, 3, 4, "How far below its place the filter begins, and where it goes after you let go" }, { "peak", "Filter Peak", "Peak", 0, 5, 0.05f, 1, 0, 3, 4, "How far above its place the filter climbs" },
        { "frise", "Filter Rise", "Rise", 1, 3000, 0.1f, 10, 200, 2, 4, "How slowly it climbs" }, { "ffall", "Filter Fall", "Fall", 5, 10000, 0.1f, 500, 700, 2, 4, "How slowly it falls back to its place" }, { "fletgo", "Filter Let Go", "Let Go", 5, 10000, 0.1f, 400, 700, 2, 4, "How slowly it closes after you let go" },
        { "rise", "Rise", "Rise", 1, 3000, 0.1f, 6, 200, 2, 5, "How slowly a note comes in" }, { "fall", "Fall", "Fall", 5, 10000, 0.1f, 600, 700, 2, 5, "How slowly it falls to Hold" }, { "hold", "Hold", "Hold", 0, 100, 1, 85, 0, 0, 5, "How much stays while the key is down" }, { "letgo", "Let Go", "Let Go", 5, 10000, 0.1f, 350, 700, 2, 5, "How slowly a note goes after you let go" },
        { "level", "Half Level", "Level", 0, 100, 1, 100, 0, 0, 5, "How loud this half is" } };
    return b;
}
inline const std::vector<Bar>& wholeBars()
{
    static const std::vector<Bar> b {
        { "mix", "Halves", "Mix", 0, 100, 1, 50, 0, 0, 0, "From the first half to the second" }, { "detune", "Halves Detune", "Tune", -50, 50, 0.5f, 5, 0, 4, 0, "Tunes the second half away from the first, so that they beat" }, { "bright", "Brilliance", "Bright", -3, 3, 0.05f, 0, 0, 3, 0, "Opens or closes the low pass of both halves" }, { "ring", "Resonance of Both", "Ring", 0, 100, 1, 0, 0, 0, 0, "Adds ring to the filters of both halves" },
        { "speed", "Slow Wave Speed", "Speed", 0.1f, 60, 0.01f, 5.5f, 4, 1, 1, "How fast the slow wave is" }, { "topitch", "Slow Wave to Pitch", "Pitch", 0, 200, 0.5f, 0, 30, 4, 1, "Vibrato. The mod wheel adds more" }, { "tofilter", "Slow Wave to Filter", "Filter", 0, 100, 1, 0, 0, 0, 1, "The slow wave opens and closes the filters" }, { "toloud", "Slow Wave to Loudness", "Loud", 0, 100, 1, 0, 0, 0, 1, "Tremolo" },
        { "rspeed", "Ring Modulator Speed", "Speed", 0.5f, 2000, 0, 90, 90, 1, 2, "The tone the sound is multiplied with: slow for a flutter, fast for bells and metal" }, { "rdepth", "Ring Modulator Depth", "Depth", 0, 100, 1, 0, 0, 0, 2, "How much of it" }, { "rrise", "Ring Modulator Rise", "Rise", 1, 3000, 0.1f, 5, 200, 2, 2, "How slowly it comes in, from the first key on" }, { "rfall", "Ring Modulator Fall", "Fall", 20, 20000, 0.1f, 2000, 1500, 2, 2, "How slowly it goes again" },
        { "tbright", "Touch to Brilliance", "Bright", 0, 100, 1, 40, 0, 0, 3, "How much brighter a hard touch is" }, { "tloud", "Touch to Loudness", "Loud", 0, 100, 1, 40, 0, 0, 3, "How much louder a hard touch is" }, { "pbright", "Pressure to Brilliance", "Bright", 0, 100, 1, 50, 0, 0, 4, "Leaning on a key makes it brighter and louder. With a keyboard that feels every key, only that key" }, { "pvibrato", "Pressure to Vibrato", "Vib.", 0, 100, 1, 25, 0, 0, 4, "Leaning on a key brings in vibrato" },
        { "scoop", "Scoop", "Scoop", 0, 100, 1, 0, 0, 4, 5, "Every note begins this much too low and slides up, like a horn player" }, { "glide", "Solstice Glide", "Glide", 0, 3000, 1, 0, 250, 2, 5, "Slides from the last note to the next" }, { "drift", "Solstice Drift", "Drift", 0, 100, 1, 45, 0, 0, 5, "No two of the sixteen circuits are quite alike. This sets how much you hear of that" } };
    return b;
}
}
