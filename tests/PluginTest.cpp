// Draws the panel to PNG, checks the plugin itself, and records the listening clip.   PluginTest <folder> [midi]      with midi: only MidiTest.cpp
#include "PluginEditor.h"
#include <cstdio>

int fails = 0; void midiTests (const juce::File& dir);       // MidiTest.cpp
#define CHECK(c, m) do { if (! (c)) { std::printf ("FAIL: %s\n", juce::String (m).toRawUTF8()); ++fails; } } while (0)
using M = juce::MidiMessage;
static void set (SynthoriumProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
juce::AudioBuffer<float> play (SynthoriumProcessor&, const juce::MidiBuffer&, int total, int size = 512, int channels = 2);
juce::AudioBuffer<float> play (SynthoriumProcessor& p, const juce::MidiBuffer& notes, int total, int size, int channels)
{
    juce::AudioBuffer<float> all (channels, total);
    for (int at = 0; at < total; at += size) { const int n = juce::jmin (size, total - at); juce::AudioBuffer<float> b (channels, n); juce::MidiBuffer m; m.addEvents (notes, at, n, -at); p.processBlock (b, m); for (int c = 0; c < channels; ++c) all.copyFrom (c, at, b, c, 0, n); }
    return all;
}
static int preset (const SynthoriumProcessor& p, const char* name) { for (int i = 0; i < p.getNumPresets(); ++i) if (p.getPresetName (i) == name) return i; CHECK (false, juce::String ("no preset ") + name); return 0; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "panels"); dir.createDirectory();
    midiTests (dir); if (argc > 2) { std::printf (fails ? "%d FAILURES\n" : "All MIDI tests passed\n", fails); return fails ? 1 : 0; }
    juce::MidiBuffer chord; for (int k : { 48, 55, 60, 64 }) { chord.addEvent (M::noteOn (1, k, 0.8f), 100); chord.addEvent (M::noteOff (1, k), 48000); }
    for (double rate : { 44100.0, 48000.0, 96000.0 }) for (int size : { 32, 333, 2048 })
    {
        SynthoriumProcessor p; p.setPlayConfigDetails (0, 2, rate, size); p.prepareToPlay (rate, size); set (p, "room", 0); const auto y = play (p, chord, 192000, size);
        CHECK (y.getMagnitude (0, 0, 100) < 1e-6f && y.getMagnitude (0, 100, 300) > 1e-4f, "the first note sounds at once and on time"); CHECK (y.getMagnitude (0, 0, 192000) < 1.0f, "no overload"); CHECK (y.getMagnitude (0, 180000, 12000) < 1e-4f, "it stops");
    }
    {   // mono, session, junk, the keys on the panel
        SynthoriumProcessor m; m.setPlayConfigDetails (0, 1, 48000, 512); m.prepareToPlay (48000, 512); CHECK (play (m, chord, 24000, 512, 1).getMagnitude (0, 0, 24000) > 0.02f, "mono");
        SynthoriumProcessor a, b; a.applyPreset (14); set (a, "metal", 133); juce::MemoryBlock s; a.getStateInformation (s); b.setStateInformation (s.getData(), (int) s.getSize());
        for (auto* q : a.getParameters()) CHECK (std::abs (q->getValue() - b.getParameters()[q->getParameterIndex()]->getValue()) < 1e-5f, "session: " + q->getName (40)); b.setStateInformation ("junk", 4);
        for (auto* q : { &a, &b }) { q->setPlayConfigDetails (0, 2, 48000, 512); q->prepareToPlay (48000, 512); } const auto x = play (a, chord, 48000), y = play (b, chord, 48000); float off = 0; for (int i = 0; i < 48000; ++i) off = juce::jmax (off, std::abs (x.getSample (0, i) - y.getSample (0, i))); std::printf ("  a session differs by %.6f at most\n", off); CHECK (off < 1e-3f, "a session sounds the same again");
        {   // every synth is found again as it was left, and a change while playing neither clicks nor hangs
            SynthoriumProcessor s; s.setPlayConfigDetails (0, 2, 48000, 256); s.prepareToPlay (48000, 256); s.applyPreset (4); set (s, "metal", 77); s.chooseSynth (comet); set (s, "a_cutoff", 777); s.chooseSynth (aurora); s.chooseSynth (constellation); CHECK (std::abs (s.apvts.getRawParameterValue ("metal")->load() - 77) < 0.6f, "the first synth as it was left"); s.chooseSynth (comet); CHECK (std::abs (s.apvts.getRawParameterValue ("a_cutoff")->load() - 777) < 2, "the Comet as it was left");
            for (int from = 0; from < synthCount; ++from) for (int to = 0; to < synthCount; ++to) { s.chooseSynth (from); play (s, {}, 48000, 256); s.keys.noteOn (1, 45, 0.8f); auto x2 = play (s, {}, 24000, 256); float worst = 0; for (int i = 1; i < 24000; ++i) worst = juce::jmax (worst, std::abs (x2.getSample (0, i) - x2.getSample (0, i - 1))); s.chooseSynth (to); const auto y2 = play (s, {}, 4096, 256); float jump = std::abs (y2.getSample (0, 0) - x2.getSample (0, 23999)); for (int i = 1; i < 4096; ++i) jump = juce::jmax (jump, std::abs (y2.getSample (0, i) - y2.getSample (0, i - 1))); CHECK (jump < worst * 1.3f + 0.01f, "a click when changing the synth"); s.keys.noteOff (1, 45, 0); play (s, {}, 480000, 256); CHECK (play (s, {}, 4800, 256).getMagnitude (0, 0, 4800) < 1e-4f, "a note hangs after changing the synth"); }
        }
        SynthoriumProcessor c; c.setPlayConfigDetails (0, 2, 48000, 512); c.prepareToPlay (48000, 512); c.keys.noteOn (1, 60, 1.0f); CHECK (play (c, {}, 9600).getMagnitude (0, 0, 9600) > 0.03f, "the keys on the panel play"); c.keys.noteOff (1, 60, 0); play (c, {}, 192000); CHECK (play (c, {}, 9600).getMagnitude (0, 0, 9600) < 1e-4f, "and let go");
    }
    {   // no glitches: sixteen notes of two voices in the smallest buffers. Every buffer must be ready well before it is due
        for (const char* heavy : { "Full Orchestra", "Northern Lights", "City Lights", "Copper Dawn", "Smokestack" }) for (int size : { 32, 64, 128 })
        {
            SynthoriumProcessor p; p.applyPreset (preset (p, heavy)); p.setPlayConfigDetails (0, 2, 48000, size); p.prepareToPlay (48000, size); std::vector<double> took; juce::AudioBuffer<float> b (2, size);
            for (int i = 0; i < 48000 * 10 / size; ++i) { juce::MidiBuffer m; if (i % (4800 / size) == 0) { const int k = (i / (4800 / size)) % 16; m.addEvent (M::noteOff (1, 36 + k * 3), 0); m.addEvent (M::noteOn (1, 36 + k * 3, 0.9f), 0); } const auto t = juce::Time::getHighResolutionTicks(); p.processBlock (b, m); took.push_back (juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t) * 48000 / size * 100); }
            std::sort (took.begin(), took.end()); double sum = 0; for (double t : took) sum += t; std::printf ("  %-16s buffers of %4d: %.1f%% of the time there is on average, %.1f%% in the slowest one in a thousand\n", heavy, size, sum / (double) took.size(), took[took.size() * 999 / 1000]); CHECK (sum / (double) took.size() < 25, "light enough");
        }
    }
    for (int i = 0; i < SynthoriumProcessor().getNumPresets(); ++i)
    {
        SynthoriumProcessor p; p.applyPreset (i); p.setPlayConfigDetails (0, 2, 48000, 256); p.prepareToPlay (48000, 256); juce::MidiBuffer held; for (int k : { 48, 55, 60, 64 }) held.addEvent (M::noteOn (1, k, 0.75f), 0);
        const auto t = juce::Time::getMillisecondCounterHiRes(); const auto y = play (p, held, 192000, 256); const double ms = juce::Time::getMillisecondCounterHiRes() - t; const float db = juce::Decibels::gainToDecibels (y.getRMSLevel (0, 0, 192000)), top = juce::Decibels::gainToDecibels (y.getMagnitude (0, 192000)); float loudest = 0; for (int a = 0; a < 170000; a += 4800) loudest = juce::jmax (loudest, y.getRMSLevel (0, a, 19200)); const float most = juce::Decibels::gainToDecibels (loudest);
        std::printf ("  %-22s %6.1f dB, at its loudest %5.1f, peak %5.1f, %4.1f%% of one core\n", p.getPresetName (i).toRawUTF8(), db, most, top, ms / 40); CHECK (most > -24 && most < -10.5f && top < -0.5f, p.getPresetName (i) + " level");
    }
    {   // the panel
        SynthoriumProcessor q; q.setPlayConfigDetails (0, 2, 48000, 512); q.prepareToPlay (48000, 512); std::unique_ptr<SynthoriumEditor> ed (dynamic_cast<SynthoriumEditor*> (q.createEditor()));
        auto shot = [&] (const char* name, float scale) { juce::MessageManager::getInstance()->runDispatchLoopUntil (120); auto f = dir.getChildFile (juce::String (name) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, scale), o); };
        shot ("first", 1.5f); q.applyPreset (0); ed->step(); for (int k : { 41, 53, 60, 69 }) q.keys.noteOn (1, k, 0.8f); play (q, {}, 14400); ed->step(); shot ("playing", 1.5f); for (const char* name : { "Streamliner", "Northern Lights", "City Lights", "Copper Dawn", "Blast Furnace" }) { q.keys.allNotesOff (0); q.applyPreset (preset (q, name)); play (q, {}, 9600); ed->step(); for (int k : { 48, 55, 64, 71 }) q.keys.noteOn (1, k, 0.8f); play (q, {}, 40000); ed->step(); shot (name, 1.5f); } ed->setSize (660, 461); shot ("small", 1.0f);
    }
    for (int part = 0; part < 5; ++part)
    {   // the listening clips: each sound plays something it is good at. The Constellation, then the Comet and the Aurora
        const double fs = 48000; juce::AudioBuffer<float> clip (2, (int) (fs * 150)); clip.clear(); double at = 0.2;
        auto scene = [&] (const char* name, double seconds, std::vector<std::array<double, 4>> notes, std::vector<std::pair<const char*, float>> more = {})      // start, length, key, touch
        {
            SynthoriumProcessor p; p.applyPreset (preset (p, name)); for (auto& [id, v] : more) set (p, id, v); p.setPlayConfigDetails (0, 2, fs, 256); p.prepareToPlay (fs, 256); juce::MidiBuffer m; for (auto& n : notes) { m.addEvent (M::noteOn (1, (int) n[2], (float) n[3]), (int) (n[0] * fs)); m.addEvent (M::noteOff (1, (int) n[2]), (int) ((n[0] + n[1]) * fs) - 1); }
            const int len = (int) ((seconds + 1.6) * fs); auto y = play (p, m, len, 256); y.applyGainRamp ((int) (seconds * fs), len - (int) (seconds * fs), 1, 0); const float gain = 0.42f / std::max (0.05f, y.getMagnitude (0, len)); std::printf ("  %d:%04.1f %s\n", (int) at / 60, std::fmod (at, 60.0), name);
            for (int c = 0; c < 2; ++c) clip.addFrom (c, (int) (at * fs), y, c, 0, juce::jmin (len, clip.getNumSamples() - (int) (at * fs)), gain); at += seconds + 0.5;
        };
        using N = std::vector<std::array<double, 4>>; auto chords = [] (std::initializer_list<std::initializer_list<int>> all, double each, double roll, double touch) { N n; double t = 0; for (auto& c : all) { double r = 0; for (int k : c) { n.push_back ({ t + r, each - r - 0.04, (double) k, touch + 0.06 * std::sin (k * 1.7) }); r += roll; } t += each; } return n; };
        if (part == 0)
        {
        scene ("Opening Night", 9.6, chords ({ { 41, 53, 60, 64, 69 }, { 43, 55, 59, 62, 67 }, { 40, 55, 59, 64, 67 }, { 45, 52, 60, 64, 72 } }, 2.3, 0.05, 0.62));
        scene ("Tine Parlour", 8.2, { { 0, 1.9, 38, .7 }, { 0.02, 1.8, 57, .6 }, { 0.04, 1.8, 60, .58 }, { 0.06, 1.8, 64, .66 }, { 1.0, .4, 69, .8 }, { 1.5, .5, 72, .72 }, { 2.0, 1.9, 43, .7 }, { 2.02, 1.8, 57, .6 }, { 2.04, 1.8, 59, .6 }, { 2.06, 1.8, 64, .62 }, { 3.0, .4, 71, .85 }, { 3.5, .5, 67, .6 }, { 4.0, 3.9, 36, .75 }, { 4.03, 3.8, 55, .6 }, { 4.06, 3.8, 59, .62 }, { 4.09, 3.8, 64, .7 }, { 4.6, .5, 67, .9 }, { 5.1, .5, 71, .8 }, { 5.6, 2.0, 74, .95 } });
        scene ("Nightclub Vibes", 6.6, { { 0, .5, 65, .7 }, { .33, .5, 69, .6 }, { .66, .5, 72, .75 }, { 1.0, 1.2, 76, .85 }, { 1.0, 1.2, 60, .5 }, { 2.0, .4, 74, .7 }, { 2.33, .4, 72, .6 }, { 2.66, .5, 69, .65 }, { 3.0, 1.0, 67, .7 }, { 3.0, 1.0, 58, .5 }, { 4.0, 2.4, 53, .6 }, { 4.05, 2.4, 60, .55 }, { 4.1, 2.4, 64, .6 }, { 4.15, 2.4, 69, .7 } });
        scene ("Rolling Mallets", 4.6, chords ({ { 48, 55, 60 }, { 50, 57, 62, 65 } }, 2.2, 0.0, 0.7));
        scene ("Bell Tower", 6.0, { { 0, 2.6, 60, .8 }, { 1.4, 2.6, 55, .7 }, { 2.8, 3.0, 48, .9 } });
        scene ("Silver Strings", 8.6, { { 0, 2.05, 45, .6 }, { 0, 2.05, 57, .55 }, { 0, 2.05, 64, .6 }, { 0, 1.05, 72, .7 }, { 1, 1.05, 71, .7 }, { 2, 2.05, 41, .65 }, { 2, 2.05, 57, .6 }, { 2, 2.05, 65, .6 }, { 2, 2.05, 69, .75 }, { 4, 2.05, 43, .75 }, { 4, 2.05, 59, .7 }, { 4, 2.05, 62, .7 }, { 4, 2.05, 74, .85 }, { 6, 2.4, 48, .8 }, { 6, 2.4, 60, .75 }, { 6, 2.4, 67, .75 }, { 6, 2.4, 76, .95 } });
        scene ("Lone Cello", 7.2, { { 0, 1.52, 45, .6 }, { 1.5, .52, 48, .65 }, { 2, 1.02, 52, .75 }, { 3, .52, 50, .7 }, { 3.5, .52, 48, .65 }, { 4, 1.02, 47, .7 }, { 5, 2.0, 45, .8 } });
        scene ("Hunting Horn", 5.4, { { 0, .75, 53, .5 }, { .8, .25, 58, .6 }, { 1.1, 1.3, 62, .75 }, { 2.4, .6, 60, .6 }, { 3.0, 2.2, 58, .95 }, { 3.0, 2.2, 53, .8 }, { 3.0, 2.2, 46, .8 } });
        scene ("Bass and Brass", 7.4, [] { N n; const int walk[] { 36, 40, 43, 45, 46, 45, 43, 40, 41, 45, 48, 50, 43, 41, 40, 38, 36 }; for (int i = 0; i < 17; ++i) n.push_back ({ i * 0.4, 0.36, (double) walk[i], i % 2 ? .72 : .85 }); for (double t : { 0.67, 1.07, 2.4, 3.87, 4.27, 6.4 }) for (int k : t < 3 ? std::vector<int> { 58, 64, 67, 72 } : t < 5 ? std::vector<int> { 57, 63, 65, 72 } : std::vector<int> { 58, 64, 69, 76 }) n.push_back ({ t, t == 2.4 || t > 6 ? 0.7 : 0.16, (double) k, .95 }); return n; }());
        scene ("Licorice Stick", 5.2, { { 0, .24, 58, .5 }, { .25, .24, 62, .55 }, { .5, .24, 65, .6 }, { .75, .24, 69, .7 }, { 1, .9, 74, .85 }, { 2, .32, 72, .7 }, { 2.33, .32, 70, .65 }, { 2.66, .32, 67, .6 }, { 3, 1.9, 65, .75 } });
        scene ("Picture Palace", 6.4, chords ({ { 43, 55, 59, 62, 67 }, { 41, 53, 57, 62, 65 }, { 36, 52, 55, 60, 64, 72 } }, 2.0, 0.0, 0.8));
        scene ("Chapel at Midnight", 6.6, chords ({ { 33, 45, 57, 60, 64 }, { 41, 48, 57, 60, 65 }, { 40, 47, 56, 59, 64 } }, 2.05, 0.0, 0.7));
        scene ("Pedal Harp", 5.4, [] { N n; const int up[] { 41, 48, 53, 57, 60, 64, 65, 69, 72, 76, 77, 81, 84, 81, 77, 72, 69, 65 }; for (int i = 0; i < 18; ++i) n.push_back ({ i * 0.16, 1.6, (double) up[i], .55 + .3 * std::sin (i * 0.2) }); n.push_back ({ 3.1, 2.2, 53, .7 }); n.push_back ({ 3.14, 2.2, 60, .6 }); n.push_back ({ 3.18, 2.2, 69, .75 }); return n; }());
        scene ("Planetrise", 9.0, chords ({ { 36, 48, 55, 62 } }, 8.6, 0.0, 0.75));
        }
        else if (part == 1)
        {
            auto line = [] (std::vector<int> k, double each, double held, double touch) { N n; for (size_t i = 0; i < k.size(); ++i) if (k[i] > 0) n.push_back ({ (double) i * each, each * held, (double) k[i], i % 4 == 0 ? touch + 0.15 : touch }); return n; };
            scene ("Comet Bass", 6.4, line ({ 33, 0, 33, 45, 0, 33, 40, 43, 29, 0, 29, 41, 0, 29, 36, 41, 31, 0, 31, 43, 0, 31, 38, 43, 33, 0, 45, 33, 0, 43, 40, 33 }, 0.2, 0.7, 0.75));
            scene ("Night Express", 6.0, line ({ 33, 33, 45, 33, 36, 33, 48, 45, 33, 33, 45, 57, 36, 33, 43, 45, 33, 33, 45, 33, 36, 33, 48, 45, 31, 43, 31, 55, 34, 46, 33, 33 }, 0.1875, 1.08, 0.7));
            scene ("Dynamo", 4.8, { { 0, 1.15, 33, .9 }, { 1.2, 1.15, 29, .9 }, { 2.4, 1.15, 31, .9 }, { 3.6, 1.1, 28, .95 } });
            scene ("Streamliner", 7.4, { { 0, .5, 57, .7 }, { .48, .5, 64, .75 }, { .96, 1.0, 69, .9 }, { 1.92, .5, 67, .7 }, { 2.4, .5, 64, .7 }, { 2.88, 1.0, 65, .85 }, { 3.84, .5, 64, .7 }, { 4.32, .5, 60, .7 }, { 4.8, 2.4, 62, .9 } });
            scene ("Whistle Stop", 4.6, { { 0, .5, 76, .7 }, { .5, .5, 79, .7 }, { 1.0, 1.0, 83, .7 }, { 2.0, .5, 81, .7 }, { 2.5, 2.0, 76, .7 } });
            scene ("Ticker Tape", 5.0, { { 0, 2.0, 45, .8 }, { 0, 2.0, 52, .8 }, { 0, 2.0, 57, .8 }, { 0, 2.0, 60, .9 }, { 2.0, 2.9, 41, .8 }, { 2.0, 2.9, 53, .8 }, { 2.0, 2.9, 57, .8 }, { 2.0, 2.9, 64, .9 } });
            scene ("Northern Lights", 9.8, chords ({ { 45, 52, 57, 60, 64 }, { 41, 53, 57, 60, 67 }, { 36, 55, 60, 64, 71 } }, 3.1, 0.0, 0.7));
            scene ("Glass Strings", 8.2, chords ({ { 50, 57, 62, 65, 69 }, { 46, 58, 62, 65, 74 }, { 43, 55, 62, 67, 70 }, { 45, 57, 61, 64, 73 } }, 2.0, 0.0, 0.7));
            scene ("Polar Brass", 5.4, { { 0, .3, 53, .9 }, { 0, .3, 60, .9 }, { 0, .3, 65, .9 }, { 0, .3, 69, .9 }, { .45, .3, 55, .85 }, { .45, .3, 60, .85 }, { .45, .3, 64, .85 }, { .45, .3, 67, .85 }, { .9, 1.3, 58, .95 }, { .9, 1.3, 62, .95 }, { .9, 1.3, 65, .95 }, { .9, 1.3, 70, .95 }, { 2.5, .3, 53, .9 }, { 2.5, .3, 60, .9 }, { 2.5, .3, 65, .9 }, { 2.5, .3, 72, .95 }, { 2.95, 2.2, 48, .95 }, { 2.95, 2.2, 60, .95 }, { 2.95, 2.2, 64, .95 }, { 2.95, 2.2, 67, .95 }, { 2.95, 2.2, 76, 1.0 } });
            scene ("Lantern Keys", 6.4, chords ({ { 45, 55, 60, 64 }, { 50, 54, 60, 65 }, { 43, 53, 59, 64 }, { 48, 52, 59, 62 } }, 1.55, 0.03, 0.7));
            scene ("Ice Pluck", 5.0, line ({ 57, 64, 69, 72, 76, 72, 69, 64, 53, 60, 65, 69, 72, 69, 65, 60, 55, 62, 67, 71, 74, 71, 67, 62, 81 }, 0.19, 1.6, 0.65));
            scene ("Winter Choir", 6.6, chords ({ { 48, 55, 64, 72 }, { 45, 57, 64, 69 }, { 41, 57, 60, 69 } }, 2.1, 0.0, 0.7));
            scene ("Searchlight", 5.6, { { 0, .7, 57, .8 }, { .72, .35, 60, .75 }, { 1.08, .35, 64, .8 }, { 1.44, 1.4, 69, .95 }, { 2.88, .7, 67, .8 }, { 3.6, 1.9, 64, .9 } });
        }
        else if (part == 2)
        {
            auto run = [] (std::vector<int> k, double each, double held, double touch) { N n; for (size_t i = 0; i < k.size(); ++i) if (k[i] > 0) n.push_back ({ (double) i * each, each * held, (double) k[i], i % 4 == 0 ? touch + 0.15 : touch }); return n; };
            scene ("Observatory Brass", 7.0, { { 0, .55, 48, .9 }, { 0, .55, 60, .9 }, { 0, .55, 67, .9 }, { 0, .55, 72, .95 }, { .7, .3, 47, .85 }, { .7, .3, 62, .85 }, { .7, .3, 67, .85 }, { .7, .3, 74, .9 }, { 1.05, 1.5, 48, .95 }, { 1.05, 1.5, 64, .95 }, { 1.05, 1.5, 67, .95 }, { 1.05, 1.5, 76, 1.0 }, { 2.8, .55, 53, .9 }, { 2.8, .55, 60, .9 }, { 2.8, .55, 65, .9 }, { 2.8, .55, 69, .9 }, { 3.5, .3, 50, .85 }, { 3.5, .3, 60, .85 }, { 3.5, .3, 65, .85 }, { 3.5, .3, 69, .85 }, { 3.85, 2.8, 43, .95 }, { 3.85, 2.8, 55, .95 }, { 3.85, 2.8, 62, .95 }, { 3.85, 2.8, 67, .95 }, { 3.85, 2.8, 71, 1.0 } });
            scene ("City Lights", 9.2, chords ({ { 45, 52, 60, 64, 71 }, { 41, 53, 60, 64, 69 }, { 38, 53, 57, 60, 64, 72 } }, 2.9, 0.0, 0.7));
            scene ("Express Elevator", 8.0, chords ({ { 48, 55, 60, 64 }, { 44, 56, 60, 63 } }, 3.95, 0.0, 0.8));
            scene ("Steel Mill", 7.2, { { 0, .85, 40, .95 }, { 0, .85, 47, .9 }, { .9, .28, 40, .85 }, { .9, .28, 47, .85 }, { 1.2, .55, 43, .95 }, { 1.2, .55, 50, .9 }, { 1.8, 1.7, 45, .95 }, { 1.8, 1.7, 52, .95 }, { 3.6, .85, 40, .95 }, { 3.6, .85, 47, .9 }, { 4.5, .28, 40, .85 }, { 4.5, .28, 47, .85 }, { 4.8, .55, 38, .95 }, { 4.8, .55, 45, .9 }, { 5.4, 1.7, 36, 1.0 }, { 5.4, 1.7, 43, 1.0 } });
            scene ("Torn Signal", 5.8, { { 0, .5, 52, .9 }, { .55, .25, 55, .85 }, { .85, .9, 57, .95 }, { 1.9, .5, 59, .9 }, { 2.45, .25, 57, .85 }, { 2.75, .5, 55, .9 }, { 3.3, 2.2, 52, 1.0 } });
            scene ("Bronze Gate", 5.0, { { 0, 2.0, 60, .8 }, { .6, 2.0, 67, .75 }, { 1.2, 2.0, 71, .8 }, { 1.8, 2.8, 48, .9 }, { 2.4, 2.4, 74, .7 } });
            scene ("Marble Stair", 5.0, run ({ 60, 67, 72, 76, 79, 76, 72, 67, 57, 64, 69, 72, 76, 72, 69, 64, 53, 60, 65, 69, 72, 69, 65, 60, 72 }, 0.19, 1.4, 0.7));
            scene ("Midnight Taxi", 6.4, run ({ 45, 0, 45, 57, 0, 45, 52, 55, 41, 0, 41, 53, 0, 41, 48, 53, 43, 0, 43, 55, 0, 43, 50, 55, 45, 0, 57, 45, 0, 55, 52, 45 }, 0.2, 0.75, 0.75));
            scene ("Rooftop Strings", 8.4, chords ({ { 45, 57, 64, 69, 72 }, { 43, 55, 62, 67, 71 }, { 41, 57, 60, 65, 69 }, { 40, 56, 59, 64, 68 } }, 2.05, 0.0, 0.7));
            scene ("Grand Concourse", 6.2, { { 0, .7, 52, .85 }, { .72, .7, 59, .85 }, { 1.44, 1.4, 64, .95 }, { 2.88, .35, 62, .8 }, { 3.24, .35, 59, .8 }, { 3.6, 2.4, 57, .95 } });
            scene ("Fog Horn", 5.6, { { 0, 5.0, 36, .8 }, { 0, 5.0, 43, .8 } });
        }
        else if (part == 3)
        {
            scene ("Copper Dawn", 13.0, { { 0, 4.0, 41, .55 }, { 0, 4.0, 53, .6 }, { 0.5, 3.4, 60, .6 }, { 0.9, 3.1, 65, .75 }, { 1.5, 2.6, 72, .9 }, { 4.1, 4.0, 39, .6 }, { 4.1, 4.0, 51, .6 }, { 4.6, 3.4, 58, .65 }, { 5.0, 1.4, 70, .85 }, { 6.4, 1.7, 67, .8 }, { 8.2, 4.6, 36, .7 }, { 8.2, 4.6, 48, .7 }, { 8.6, 4.2, 60, .7 }, { 8.9, 3.9, 64, .75 }, { 9.3, 3.5, 67, .85 }, { 9.9, 2.9, 76, 1.0 } });
            scene ("Brass Section", 6.2, { { 0, .55, 53, .9 }, { 0, .55, 60, .9 }, { 0, .55, 65, .9 }, { 0, .55, 69, .95 }, { .7, .3, 55, .85 }, { .7, .3, 62, .85 }, { .7, .3, 67, .85 }, { .7, .3, 71, .9 }, { 1.05, 1.6, 57, .95 }, { 1.05, 1.6, 64, .95 }, { 1.05, 1.6, 69, .95 }, { 1.05, 1.6, 72, 1.0 }, { 2.9, .3, 58, .85 }, { 2.9, .3, 62, .85 }, { 2.9, .3, 65, .85 }, { 2.9, .3, 74, .9 }, { 3.3, 2.7, 48, .95 }, { 3.3, 2.7, 60, .95 }, { 3.3, 2.7, 64, .95 }, { 3.3, 2.7, 67, .95 }, { 3.3, 2.7, 76, 1.0 } });
            scene ("Lone Sailor", 7.6, { { 0, .7, 57, .7 }, { .72, .7, 62, .8 }, { 1.44, 1.6, 65, .95 }, { 3.0, .4, 64, .75 }, { 3.4, .4, 62, .7 }, { 3.8, 1.0, 60, .8 }, { 4.8, .5, 57, .7 }, { 5.3, 2.2, 62, .95 } });
            scene ("Tidal Strings", 8.4, chords ({ { 43, 55, 62, 67, 70 }, { 39, 55, 58, 63, 67 }, { 41, 53, 60, 65, 69 }, { 38, 54, 57, 62, 66 } }, 2.05, 0.0, 0.7));
            scene ("Paper Lantern", 6.4, chords ({ { 45, 57, 60, 64, 67 }, { 50, 57, 60, 65, 69 }, { 43, 55, 59, 62, 65 }, { 48, 55, 59, 64 } }, 1.55, 0.03, 0.7));
            scene ("Tidal Bass", 5.0, [] { N n; const int k[] { 38, 0, 38, 50, 0, 38, 45, 48, 34, 0, 34, 46, 0, 34, 41, 46, 36, 0, 36, 48, 0, 36, 43, 48, 38 }; for (int i = 0; i < 25; ++i) if (k[i]) n.push_back ({ i * 0.19, 0.15, (double) k[i], i % 4 ? .75 : .95 }); return n; }());
            scene ("Reed and Water", 6.0, { { 0, .5, 69, .6 }, { .5, .5, 72, .65 }, { 1.0, 1.4, 76, .8 }, { 2.4, .4, 74, .65 }, { 2.8, .4, 72, .6 }, { 3.2, .8, 67, .7 }, { 4.0, 1.9, 69, .75 } });
            scene ("Jingle Bounce", 5.0, chords ({ { 47, 59, 63, 66 }, { 45, 57, 61, 64 } }, 2.4, 0.0, 0.8));
            scene ("Bronze Sun", 5.6, { { 0, 2.4, 48, .85 }, { .7, 2.4, 60, .75 }, { 1.4, 2.4, 63, .8 }, { 2.1, 3.2, 55, .85 }, { 2.8, 2.6, 72, .7 } });
            scene ("First Light", 9.0, chords ({ { 36, 48, 55, 60, 64 } }, 8.0, 0.0, 0.8));
        }
        else
        {
            auto run = [] (std::vector<int> k, double each, double held, double touch) { N n; for (size_t i = 0; i < k.size(); ++i) if (k[i] > 0) n.push_back ({ (double) i * each, each * held, (double) k[i], i % 4 == 0 ? touch + 0.15 : touch }); return n; };
            scene ("Blast Furnace", 9.0, { { 0, 1.7, 40, .95 }, { 1.8, .4, 40, .85 }, { 2.25, .8, 43, .95 }, { 3.15, 1.3, 45, .95 }, { 4.5, 1.7, 36, 1.0 }, { 6.3, .4, 38, .9 }, { 6.75, 2.2, 40, 1.0 } });
            scene ("Lookout", 9.9, [] { N n; for (int i = 0; i < 32; ++i) { const int root = i < 16 ? 48 : i < 24 ? 53 : 55; const double t = i * 0.305; n.push_back ({ t, .2, (double) root - 12, i % 2 ? .75 : .95 }); if (i % 8 == 0 || i % 8 == 3 || i % 8 == 6) for (int k : { 0, 4, 7, 12 }) n.push_back ({ t, .26, (double) root + k, .9 }); } return n; }());
            scene ("Big Top Brass", 7.0, { { 0, .5, 48, .9 }, { 0, .5, 60, .9 }, { 0, .5, 65, .9 }, { 0, .5, 69, .95 }, { .62, .3, 48, .85 }, { .62, .3, 62, .85 }, { .62, .3, 67, .85 }, { .62, .3, 71, .9 }, { 1.0, 1.5, 48, .95 }, { 1.0, 1.5, 60, .95 }, { 1.0, 1.5, 64, .95 }, { 1.0, 1.5, 67, 1.0 }, { 2.8, .5, 48, .9 }, { 2.8, .5, 60, .9 }, { 2.8, .5, 65, .9 }, { 2.8, .5, 69, .95 }, { 3.42, .3, 48, .85 }, { 3.42, .3, 60, .85 }, { 3.42, .3, 64, .85 }, { 3.42, .3, 67, .9 }, { 3.8, 2.8, 43, .95 }, { 3.8, 2.8, 59, .95 }, { 3.8, 2.8, 62, .95 }, { 3.8, 2.8, 67, 1.0 }, { 3.8, 2.8, 74, 1.0 } });
            scene ("Rolling Mill", 6.4, { { 0, 3.0, 40, .95 }, { 3.1, 3.2, 33, 1.0 } });
            scene ("Arc Welder", 5.8, { { 0, .5, 52, .9 }, { .55, .25, 55, .85 }, { .85, .9, 59, .95 }, { 1.9, .5, 62, .9 }, { 2.45, .25, 59, .85 }, { 2.75, .5, 57, .9 }, { 3.3, 2.2, 52, 1.0 } });
            scene ("Night Shift", 8.4, chords ({ { 45, 57, 60, 64, 69 }, { 41, 57, 60, 65, 72 }, { 48, 55, 60, 64, 67 }, { 43, 55, 59, 62, 71 } }, 2.05, 0.0, 0.7));
            scene ("Girder Bass", 5.0, run ({ 40, 0, 40, 52, 0, 40, 47, 50, 36, 0, 36, 48, 0, 36, 43, 48, 38, 0, 38, 50, 0, 38, 45, 50, 40 }, 0.19, 0.8, 0.8));
            scene ("Ore Train", 7.0, { { 0, 3.4, 40, .85 }, { 0, 3.4, 47, .85 }, { 0, 3.4, 52, .85 }, { 0, 3.4, 55, .9 }, { 3.5, 3.4, 36, .85 }, { 3.5, 3.4, 48, .85 }, { 3.5, 3.4, 52, .85 }, { 3.5, 3.4, 55, .9 } });
            scene ("Punch Press", 4.6, [] { N n; for (double t : { 0.0, .57, .95, 1.52, 2.28, 2.85, 3.23, 3.8 }) for (int k : t < 2 ? std::vector<int> { 40, 52, 59, 64 } : t < 3.5 ? std::vector<int> { 43, 50, 59, 62 } : std::vector<int> { 45, 52, 57, 61 }) n.push_back ({ t, .24, (double) k, .95 }); return n; }());
            scene ("Whistle at Five", 5.8, { { 0, .6, 64, .8 }, { .6, .6, 67, .8 }, { 1.2, 1.2, 71, .9 }, { 2.4, .6, 69, .8 }, { 3.0, .6, 67, .8 }, { 3.6, 2.0, 64, .85 } });
            scene ("Steel Rain", 8.6, chords ({ { 40, 55, 59, 66 }, { 36, 55, 60, 64 } }, 4.2, 0.12, 0.75));
        }
        clip.setSize (2, juce::jmin (clip.getNumSamples(), (int) ((at + 1.4) * fs)), true);
        auto f = dir.getChildFile (juce::String ("clip") + juce::String (part + 1) + ".wav"); f.deleteFile(); std::unique_ptr<juce::OutputStream> o = f.createOutputStream(); juce::WavAudioFormat wav; if (auto w = wav.createWriterFor (o, juce::AudioFormatWriterOptions().withSampleRate (fs).withNumChannels (2).withBitsPerSample (24))) w->writeFromAudioSampleBuffer (clip, 0, clip.getNumSamples()); else CHECK (false, "the clip is written");
    }
    std::printf (fails ? "%d FAILURES\n" : "All plugin tests passed\n", fails); return fails ? 1 : 0;
}
