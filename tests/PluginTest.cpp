// Draws the panel to PNG, checks the plugin itself, and records the listening clip.   PluginTest <folder>
#include "PluginEditor.h"
#include <cstdio>

static int fails = 0;
#define CHECK(c, m) do { if (! (c)) { std::printf ("FAIL: %s\n", juce::String (m).toRawUTF8()); ++fails; } } while (0)
using M = juce::MidiMessage;
static void set (SynthoriumProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static juce::AudioBuffer<float> play (SynthoriumProcessor& p, const juce::MidiBuffer& notes, int total, int size = 512, int channels = 2)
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
        SynthoriumProcessor c; c.setPlayConfigDetails (0, 2, 48000, 512); c.prepareToPlay (48000, 512); c.keys.noteOn (1, 60, 1.0f); CHECK (play (c, {}, 9600).getMagnitude (0, 0, 9600) > 0.03f, "the keys on the panel play"); c.keys.noteOff (1, 60, 0); play (c, {}, 192000); CHECK (play (c, {}, 9600).getMagnitude (0, 0, 9600) < 1e-4f, "and let go");
    }
    {   // no glitches: sixteen notes of two voices in the smallest buffers. Every buffer must be ready well before it is due
        for (int size : { 32, 64, 128 })
        {
            SynthoriumProcessor p; p.applyPreset (preset (p, "Full Orchestra")); p.setPlayConfigDetails (0, 2, 48000, size); p.prepareToPlay (48000, size); std::vector<double> took; juce::AudioBuffer<float> b (2, size);
            for (int i = 0; i < 48000 * 10 / size; ++i) { juce::MidiBuffer m; if (i % (4800 / size) == 0) { const int k = (i / (4800 / size)) % 16; m.addEvent (M::noteOff (1, 36 + k * 3), 0); m.addEvent (M::noteOn (1, 36 + k * 3, 0.9f), 0); } const auto t = juce::Time::getHighResolutionTicks(); p.processBlock (b, m); took.push_back (juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t) * 48000 / size * 100); }
            std::sort (took.begin(), took.end()); double sum = 0; for (double t : took) sum += t; std::printf ("  buffers of %4d: %.1f%% of the time there is on average, %.1f%% in the slowest one in a thousand\n", size, sum / (double) took.size(), took[took.size() * 999 / 1000]); CHECK (sum / (double) took.size() < 25, "light enough");
        }
    }
    for (int i = 0; i < SynthoriumProcessor().getNumPresets(); ++i)
    {
        SynthoriumProcessor p; p.applyPreset (i); p.setPlayConfigDetails (0, 2, 48000, 256); p.prepareToPlay (48000, 256); juce::MidiBuffer held; for (int k : { 48, 55, 60, 64 }) held.addEvent (M::noteOn (1, k, 0.75f), 0);
        const auto t = juce::Time::getMillisecondCounterHiRes(); const auto y = play (p, held, 192000, 256); const double ms = juce::Time::getMillisecondCounterHiRes() - t; const float db = juce::Decibels::gainToDecibels (y.getRMSLevel (0, 0, 192000)), top = juce::Decibels::gainToDecibels (y.getMagnitude (0, 192000));
        std::printf ("  %-22s %6.1f dB, peak %5.1f, %4.1f%% of one core\n", p.getPresetName (i).toRawUTF8(), db, top, ms / 40); CHECK (db > -36 && db < -11 && top < -0.5f, p.getPresetName (i) + " level");
    }
    {   // the panel
        SynthoriumProcessor q; q.setPlayConfigDetails (0, 2, 48000, 512); q.prepareToPlay (48000, 512); std::unique_ptr<SynthoriumEditor> ed (dynamic_cast<SynthoriumEditor*> (q.createEditor()));
        auto shot = [&] (const char* name, float scale) { juce::MessageManager::getInstance()->runDispatchLoopUntil (120); auto f = dir.getChildFile (juce::String (name) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, scale), o); };
        shot ("first", 1.5f); q.applyPreset (0); ed->step(); for (int k : { 41, 53, 60, 69 }) q.keys.noteOn (1, k, 0.8f); play (q, {}, 14400); ed->step(); shot ("playing", 1.5f); ed->setSize (660, 461); shot ("small", 1.0f);
    }
    {   // the listening clip: each sound plays something it is good at
        const double fs = 48000; juce::AudioBuffer<float> clip (2, (int) (fs * 150)); clip.clear(); double at = 0.2;
        auto scene = [&] (const char* name, double seconds, std::vector<std::array<double, 4>> notes, std::vector<std::pair<const char*, float>> more = {})      // start, length, key, touch
        {
            SynthoriumProcessor p; p.applyPreset (preset (p, name)); for (auto& [id, v] : more) set (p, id, v); p.setPlayConfigDetails (0, 2, fs, 256); p.prepareToPlay (fs, 256); juce::MidiBuffer m; for (auto& n : notes) { m.addEvent (M::noteOn (1, (int) n[2], (float) n[3]), (int) (n[0] * fs)); m.addEvent (M::noteOff (1, (int) n[2]), (int) ((n[0] + n[1]) * fs) - 1); }
            const int len = (int) ((seconds + 1.6) * fs); auto y = play (p, m, len, 256); y.applyGainRamp ((int) (seconds * fs), len - (int) (seconds * fs), 1, 0); const float gain = 0.42f / std::max (0.05f, y.getMagnitude (0, len)); std::printf ("  %d:%04.1f %s\n", (int) at / 60, std::fmod (at, 60.0), name);
            for (int c = 0; c < 2; ++c) clip.addFrom (c, (int) (at * fs), y, c, 0, juce::jmin (len, clip.getNumSamples() - (int) (at * fs)), gain); at += seconds + 0.5;
        };
        using N = std::vector<std::array<double, 4>>; auto chords = [] (std::initializer_list<std::initializer_list<int>> all, double each, double roll, double touch) { N n; double t = 0; for (auto& c : all) { double r = 0; for (int k : c) { n.push_back ({ t + r, each - r - 0.04, (double) k, touch + 0.06 * std::sin (k * 1.7) }); r += roll; } t += each; } return n; };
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
        scene ("Planetrise", 9.0, chords ({ { 36, 48, 55, 62 } }, 8.6, 0.0, 0.75)); clip.setSize (2, juce::jmin (clip.getNumSamples(), (int) ((at + 1.4) * fs)), true);
        auto f = dir.getChildFile ("clip.wav"); f.deleteFile(); std::unique_ptr<juce::OutputStream> o = f.createOutputStream(); juce::WavAudioFormat wav; if (auto w = wav.createWriterFor (o, juce::AudioFormatWriterOptions().withSampleRate (fs).withNumChannels (2).withBitsPerSample (24))) w->writeFromAudioSampleBuffer (clip, 0, clip.getNumSamples()); else CHECK (false, "the clip is written");
    }
    std::printf (fails ? "%d FAILURES\n" : "All plugin tests passed\n", fails); return fails ? 1 : 0;
}
