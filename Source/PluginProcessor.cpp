#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace synthorium;

namespace
{
    const char* const order[] = { "first", "second", "mode", "split", "octave", "mix", "detune", "timbre", "timbretouch", "loudtouch", "metal", "bright", "life",
                                  "attack", "decay", "release", "glide", "vibspeed", "vibdepth", "vibdelay", "warmth", "chorus", "room", "level" };
    const char* const analogOrder[] = { "a_range", "a_saw", "a_pulse", "a_sub", "a_subshape", "a_noise", "a_width", "a_pwm", "a_pwmfrom", "a_cutoff", "a_res", "a_env", "a_lfofilter", "a_follow", "a_touch",
                                        "a_attack", "a_decay", "a_sustain", "a_release", "a_gate", "a_lforate", "a_lfoshape", "a_lfodelay", "a_vibrato", "a_glide", "a_life", "a_keys", "a_bass", "a_ensemble", "a_arp", "a_arprate",
                                        "a_level2", "a_wave2", "a_range2", "a_fine", "a_cross", "a_sync", "a_pitchenv", "a_slope", "a_fattack", "a_fdecay", "a_fsustain", "a_frelease", "a_span" };
    const char* const wayOut[] = { "warmth", "chorus", "room", "level" };
    juce::String keyName (int k) { return juce::MidiMessage::getMidiNoteName (k, true, true, 4); }
}

juce::AudioProcessorValueTreeState::ParameterLayout SynthoriumProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    using R = juce::NormalisableRange<float>;
    auto id = [] (const char* s) { return juce::ParameterID { s, 1 }; };
    auto knob = [&] (const char* s, const char* name, float lo, float hi, float step, float def, float centre = 0)
    { R r (lo, hi, step); if (centre > 0) r.setSkewForCentre (centre); layout.add (std::make_unique<juce::AudioParameterFloat> (id (s), name, r, def)); };
    auto list = [&] (const char* s, const char* name, const juce::StringArray& items, int def) { layout.add (std::make_unique<juce::AudioParameterChoice> (id (s), name, items, def)); };
    juce::StringArray names; for (const auto& v : voices()) names.add (v.name);

    list ("first", "First Voice", names, 0); list ("second", "Second Voice", names, 10);
    list ("mode", "Voices", { "First Only", "Together", "Split" }, oneVoice);
    layout.add (std::make_unique<juce::AudioParameterInt> (id ("split"), "Split Key", 36, 84, 60, juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int k, int) { return keyName (k); })));
    list ("octave", "Second Octave", { "2 Down", "1 Down", "As Played", "1 Up", "2 Up" }, 2);
    knob ("mix", "Mix", 0, 100, 1, 50);
    knob ("detune", "Detune", -50, 50, 0.5f, 0);
    knob ("timbre", "Timbre", 0, 100, 1, 50);
    knob ("timbretouch", "Timbre Touch", 0, 100, 1, 70);
    knob ("loudtouch", "Loud Touch", 0, 100, 1, 60);
    knob ("metal", "Metal", 0, 200, 1, 100);
    knob ("bright", "Bright", -12, 12, 0.1f, 0);
    knob ("life", "Life", 0, 100, 1, 40);
    knob ("attack", "Attack", 0, 4000, 1, 0, 400);
    knob ("decay", "Decay", 25, 400, 1, 100, 100);
    knob ("release", "Release", 25, 800, 1, 100, 100);
    knob ("glide", "Glide", 0, 2000, 1, 0, 250);
    knob ("vibspeed", "Vibrato Speed", 0.1f, 10, 0.01f, 5.2f, 3);
    knob ("vibdepth", "Vibrato Depth", 0, 100, 0.5f, 0, 20);
    knob ("vibdelay", "Vibrato Delay", 0, 3, 0.01f, 0.4f, 0.7f);
    knob ("warmth", "Warmth", 0, 100, 1, 35);
    knob ("chorus", "Chorus", 0, 100, 1, 0);
    knob ("room", "Room", 0, 100, 1, 24);
    knob ("level", "Level", -30, 12, 0.1f, 0);

    // the Comet and the Aurora
    list ("synth", "Synth", { SynthoriumProcessor::getSynthName (0), SynthoriumProcessor::getSynthName (1), SynthoriumProcessor::getSynthName (2), SynthoriumProcessor::getSynthName (3) }, constellation);
    list ("a_range", "Range", { "16'", "8'", "4'", "2'" }, 1);
    knob ("a_saw", "Saw", 0, 100, 1, 100); knob ("a_pulse", "Pulse", 0, 100, 1, 0); knob ("a_sub", "Sub", 0, 100, 1, 0);
    list ("a_subshape", "Sub Shape", { "1 Octave Down", "2 Octaves Down", "2 Down, Thin" }, 0);
    knob ("a_noise", "Noise", 0, 100, 0.5f, 0); knob ("a_width", "Width", 50, 95, 0.5f, 50); knob ("a_pwm", "Width Motion", 0, 100, 1, 0);
    list ("a_pwmfrom", "Width Moved By", { "By Hand", "Slow Wave", "Envelope" }, 1);
    knob ("a_cutoff", "Cutoff", 20, 20000, 0, 2000, 900); knob ("a_res", "Resonance", 0, 100, 0.5f, 0); knob ("a_env", "Filter Envelope", -100, 100, 1, 40);
    knob ("a_lfofilter", "Filter Wave", 0, 100, 0.5f, 0); knob ("a_follow", "Key Follow", 0, 100, 1, 50); knob ("a_touch", "Touch", 0, 100, 1, 30);
    knob ("a_attack", "Rise", 1.5f, 4000, 0.1f, 2, 250); knob ("a_decay", "Fall", 2, 12000, 0.1f, 500, 700); knob ("a_sustain", "Hold", 0, 100, 1, 60); knob ("a_release", "Let Go", 2, 12000, 0.1f, 200, 700);
    list ("a_gate", "Loudness", { "Envelope", "Gate" }, 0);
    knob ("a_lforate", "Wave Speed", 0.1f, 30, 0.01f, 5, 3); list ("a_lfoshape", "Wave Shape", { "Triangle", "Square", "Random", "Noise" }, 0); knob ("a_lfodelay", "Wave Delay", 0, 3, 0.01f, 0, 0.7f);
    knob ("a_vibrato", "Vibrato", 0, 400, 0.5f, 0, 40); knob ("a_glide", "Portamento", 0, 3000, 1, 0, 250); knob ("a_life", "Drift", 0, 100, 1, 40);
    list ("a_keys", "Keys", { "Normal", "Special" }, 0); list ("a_bass", "Bass", { "More", "As It Is", "Less", "Least" }, 1); list ("a_ensemble", "Ensemble", { "Off", "I", "II", "I + II" }, 0);
    list ("a_arp", "Arpeggio", { "Off", "Up", "Down", "Up and Down", "Random" }, 0); list ("a_arprate", "Arpeggio Speed", { "1/4", "1/8", "1/8 Triplet", "1/16", "1/16 Triplet", "1/32", "Slow Wave" }, 3);
    // the Meridian's second oscillator and second envelope
    knob ("a_level2", "Second Level", 0, 100, 1, 0); list ("a_wave2", "Second Wave", { "Saw", "Pulse", "Triangle", "Sine" }, 0); list ("a_range2", "Second Range", { "16'", "8'", "4'", "2'", "Slow" }, 1);
    knob ("a_fine", "Fine Tune", -50, 50, 0.5f, 0); knob ("a_cross", "Cross Modulation", 0, 100, 0.5f, 0); list ("a_sync", "Sync", { "Off", "On" }, 0); knob ("a_pitchenv", "Pitch Envelope", -24, 24, 0.5f, 0);
    list ("a_slope", "Slope", { "24 dB", "12 dB" }, 0);
    knob ("a_fattack", "Filter Rise", 1.5f, 4000, 0.1f, 2, 250); knob ("a_fdecay", "Filter Fall", 2, 12000, 0.1f, 500, 700); knob ("a_fsustain", "Filter Hold", 0, 100, 1, 50); knob ("a_frelease", "Filter Let Go", 2, 12000, 0.1f, 300, 700);
    list ("a_span", "Arpeggio Octaves", { "1 Octave", "2 Octaves", "3 Octaves", "4 Octaves" }, 0);
    return layout;
}

SynthoriumProcessor::SynthoriumProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "STATE", createLayout())
{
    for (auto* s : order) knobs.push_back (apvts.getRawParameterValue (s));
    for (auto* s : analogOrder) dials.push_back (apvts.getRawParameterValue (s));
    which = apvts.getRawParameterValue ("synth"); sky.prepare (48000); analog.prepare (48000);
}
juce::String SynthoriumProcessor::getSynthName (int i) { static const char* const n[] { "Constellation '82", "Comet '82", "Aurora '84", "Meridian '81" }; return n[juce::jlimit (0, (int) synthCount - 1, i)]; }

bool SynthoriumProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void SynthoriumProcessor::prepareToPlay (double rate, int) { sky.prepare (rate); analog.prepare (rate); playing = getSynth(); lastPeak = 0; }
void SynthoriumProcessor::silence() { sky.panic(); analog.panic(); lastPeak = 0; }
void SynthoriumProcessor::render (float* l, float* r, int n) { if (playing == constellation) sky.render (l, r, n, now); else analog.render (l, r, n, nowAnalog); }

void SynthoriumProcessor::read()
{
    size_t n = 0; auto next = [&] { return knobs[n++]->load (std::memory_order_relaxed); }; auto& s = now;
    first = (int) next(); second = (int) next(); s.mode = (int) next(); s.splitKey = (int) next(); s.octave = (int) next() - 2; s.mix = next() / 100; s.detune = next();
    s.timbre = next() / 100; s.timbreTouch = next() / 100; s.loudTouch = next() / 100; s.metal = next() / 100; s.bright = next(); s.life = next() / 100;
    s.attack = next() / 1000; s.decay = next() / 100; s.release = next() / 100; s.glide = next() / 1000;
    s.vibSpeed = next(); s.vibDepth = next(); s.vibDelay = next(); s.warmth = next() / 100; s.chorus = next() / 100; s.room = next() / 100; s.level = juce::Decibels::decibelsToGain (next());

    n = 0; auto dial = [&] { return dials[n++]->load (std::memory_order_relaxed); }; auto& a = nowAnalog; static_cast<Finish&> (a) = s;
    a.octave = (int) dial() - 1; a.saw = dial() / 100; a.pulse = dial() / 100; a.sub = dial() / 100; a.subShape = (int) dial(); a.noise = dial() / 100; a.width = dial() / 100; a.pwm = dial() / 100; a.pwmFrom = (int) dial();
    a.cutoff = dial(); a.resonance = dial() / 100; a.envelope = dial() / 100; a.lfoFilter = dial() / 100; a.follow = dial() / 100; a.touch = dial() / 100;
    a.attack = dial() / 1000; a.decay = dial() / 1000; a.sustain = dial() / 100; a.release = dial() / 1000; a.gate = dial() > 0.5f;
    a.lfoRate = dial(); a.lfoShape = (int) dial(); a.lfoDelay = dial(); a.vibrato = dial(); a.glide = dial() / 1000; a.life = dial() / 100;
    const bool special = dial() > 0.5f; a.mono = playing == comet; a.legato = a.mono && special; a.unison = ! a.mono && special; a.thin = (int) dial(); a.ensemble = (int) dial(); if (a.mono) a.ensemble = 0;
    a.arp = (int) dial(); if (playing == aurora) a.arp = arpOff; const int speed = (int) dial(); static const double steps[] { 1, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125 };
    a.level2 = dial() / 100; a.wave2 = (int) dial(); a.octave2 = (int) dial() - 1; if (a.octave2 == 3) a.octave2 = -3;
    a.fine = dial(); a.cross = dial() / 100; a.sync = dial() > 0.5f; a.pitchEnvelope = dial(); a.gentle = dial() > 0.5f; a.fAttack = dial() / 1000; a.fDecay = dial() / 1000; a.fSustain = dial() / 100; a.fRelease = dial() / 1000; a.span = 1 + (int) dial();
    a.two = playing == meridian; a.notes = a.two ? 8 : 6; if (a.two) a.ensemble = 0; else { a.gentle = false; a.span = 1; }
    a.bpm = 120; a.playing = false; if (auto* head = getPlayHead()) if (const auto pos = head->getPosition()) { if (const auto b = pos->getBpm(); b && *b > 1) a.bpm = *b; if (const auto q = pos->getPpqPosition(); q && pos->getIsPlaying()) { a.playing = true; a.beat = *q; } }
    if (speed == 6) { a.arpStep = a.bpm / 60 / a.lfoRate; a.playing = false; } else a.arpStep = steps[speed];
}

void SynthoriumProcessor::event (const juce::MidiMessage& m)
{
    const bool stars = playing == constellation; const int key = m.getNoteNumber();
    if (m.isNoteOn()) { if (stars) sky.noteOn (key, m.getFloatVelocity(), first, second, now); else analog.noteOn (key, m.getFloatVelocity(), nowAnalog); }
    else if (m.isNoteOff()) { if (stars) sky.noteOff (key); else analog.noteOff (key, nowAnalog); }
    else if (m.isSustainPedalOn() || m.isSustainPedalOff()) { sky.setPedal (m.isSustainPedalOn()); analog.setPedal (m.isSustainPedalOn()); }
    else if (m.isPitchWheel()) { const float b = 2.0f * (float) (m.getPitchWheelValue() - 8192) / 8192.0f; sky.setBend (b); analog.setBend (b); }
    else if (m.isControllerOfType (1)) { const float v = (float) m.getControllerValue() / 127.0f; sky.setWheel (v); analog.setWheel (v); }
    else if (m.isChannelPressure()) { const float v = (float) m.getChannelPressureValue() / 127.0f; sky.setPressure (v); analog.setPressure (v); }
    else if (m.isAllSoundOff()) silence();
    else if (m.isAllNotesOff()) { sky.setPedal (false); analog.setPedal (false); for (int k = 0; k < 128; ++k) { if (stars) sky.noteOff (k); else analog.noteOff (k, nowAnalog); } }
}

void SynthoriumProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples(), outs = buffer.getNumChannels(); if (outs == 0 || total == 0) return;
    buffer.clear(); if (panic.exchange (false)) silence();
    const int wanted = getSynth(); const bool leaving = wanted != playing && lastPeak > 1e-5f; if (wanted != playing && ! leaving) { silence(); playing = wanted; }        // a synth that is still heard fades out first
    keys.processNextMidiBuffer (midi, 0, total, true); if (! leaving) read(); const double startBeat = nowAnalog.beat;
    float spare[256]; auto* left = buffer.getWritePointer (0); auto* right = outs > 1 ? buffer.getWritePointer (1) : nullptr;
    auto play = [&] (int at, int end)
    {
        while (at < end)
        {
            const int n = juce::jmin (256, end - at); nowAnalog.beat = startBeat + at / getSampleRate() * nowAnalog.bpm / 60; render (left + at, right != nullptr ? right + at : spare, n);
            if (right == nullptr) for (int i = 0; i < n; ++i) left[at + i] = 0.5f * (left[at + i] + spare[i]);
            at += n;
        }
    };
    int at = 0;
    for (const auto m : midi) { const int when = juce::jlimit (at, total, m.samplePosition); play (at, when); at = when; event (m.getMessage()); }
    play (at, total); midi.clear();
    if (leaving) { buffer.applyGainRamp (0, total, 1, 0); silence(); playing = wanted; } else lastPeak = juce::jmax (lastPeak * 0.5f, buffer.getMagnitude (0, total));
}

// ---------------------------------------------------------------- presets and sessions
namespace
{
    struct Preset { const char *name, *first, *second; std::vector<std::pair<const char*, float>> set; };       // over the defaults, and over what the first voice brings along
    const std::vector<Preset>& presetTable()
    {
        static const std::vector<Preset> t {
            { "Opening Night",        "Crystal Piano",  "Silver Strings",   { { "mode", together }, { "mix", 36 }, { "room", 34 }, { "chorus", 18 } } },
            { "Crystal Piano",        "Crystal Piano",  "Slow Curtain",     {} },
            { "Tine Parlour",         "Tine Parlour",   "Silver Strings",   {} },
            { "Last Call",            "Tine Parlour",   "Upright Bass",     { { "mode", split }, { "split", 52 }, { "timbre", 38 }, { "warmth", 60 }, { "room", 26 } } },
            { "Saloon Upright",       "Saloon Upright", "Upright Bass",     { { "warmth", 50 } } },
            { "Drawing Room",         "Clavecin",       "Chapel Pipes",     { { "loudtouch", 20 } } },
            { "Nightclub Vibes",      "Nightclub Vibes", "Rosewood",        {} },
            { "Sleeping Car",         "Rosewood",       "Slow Curtain",     { { "mode", together }, { "mix", 40 }, { "room", 40 } } },
            { "Rolling Mallets",      "Rolling Mallets", "Rosewood",        {} },
            { "Music Box",            "Sugar Celesta",  "Pedal Harp",       { { "mode", together }, { "octave", 2 }, { "mix", 40 } } },
            { "Bell Tower",           "Observatory Bell", "Marble Choir",   { { "mode", together }, { "mix", 40 }, { "release", 150 } } },
            { "Bronze Court",         "Bronze Court",   "Orrery",           {} },
            { "Silver Strings",       "Silver Strings", "Slow Curtain",     {} },
            { "Slow Curtain",         "Slow Curtain",   "Silver Strings",   {} },
            { "Full Orchestra",       "Silver Strings", "Hunting Horn",     { { "mode", together }, { "octave", 1 }, { "mix", 52 }, { "room", 46 }, { "timbretouch", 90 } } },
            { "Lone Cello",           "Lone Cello",     "Pedal Harp",       { { "glide", 60 } } },
            { "Hunting Horn",         "Hunting Horn",   "Silver Strings",   { { "timbretouch", 90 } } },
            { "Big Band Brass",       "Big Band Brass", "Upright Bass",     { { "warmth", 45 } } },
            { "Bass and Brass",       "Upright Bass",   "Big Band Brass",   { { "mode", split }, { "split", 55 }, { "room", 22 }, { "warmth", 45 } } },
            { "Straight Mute",        "Straight Mute",  "Licorice Stick",   { { "glide", 30 } } },
            { "Paper Flute",          "Paper Flute",    "Pedal Harp",       {} },
            { "Licorice Stick",       "Licorice Stick", "Paper Flute",      { { "glide", 40 } } },
            { "Marble Choir",         "Marble Choir",   "Chapel Pipes",     {} },
            { "Chapel at Midnight",   "Chapel Pipes",   "Marble Choir",     { { "mode", together }, { "mix", 45 }, { "loudtouch", 15 }, { "room", 70 }, { "level", -4 } } },
            { "Picture Palace",       "Picture Palace", "Sugar Celesta",    { { "loudtouch", 20 }, { "level", -3 } } },
            { "Pedal Harp",           "Pedal Harp",     "Slow Curtain",     {} },
            { "Planetrise",           "Planetrise",     "Slow Curtain",     {} },
            { "Comet Tail",           "Comet Tail",     "Planetrise",       { { "mode", together }, { "mix", 40 } } },
            { "Radio Ether",          "Radio Ether",    "Marble Choir",     { { "mode", together }, { "mix", 40 }, { "warmth", 60 } } },
            { "Orrery",               "Orrery",         "Planetrise",       { { "mode", together }, { "mix", 35 } } },
        };
        return t;
    }
    struct AnalogPreset { const char* name; int synth; std::vector<std::pair<const char*, float>> set; };           // over the defaults
    const std::vector<AnalogPreset>& analogTable()
    {
        static const std::vector<AnalogPreset> t {
#include "AnalogPresets.inc"
        };
        return t;
    }
    int find (const char* name) { const auto& v = voices(); for (size_t i = 0; i < v.size(); ++i) if (juce::String (v[i].name) == name) return (int) i; jassertfalse; return 0; }
    void setTo (juce::AudioProcessorValueTreeState& s, const char* id, float v) { auto* p = s.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); }
}
int SynthoriumProcessor::getNumPresets() const { return (int) (presetTable().size() + analogTable().size()); }
int SynthoriumProcessor::getPresetSynth (int i) const { const int stars = (int) presetTable().size(); return i < stars || i >= getNumPresets() ? (int) constellation : analogTable()[(size_t) (i - stars)].synth; }
juce::String SynthoriumProcessor::getPresetName (int i) const { return juce::isPositiveAndBelow (i, getNumPresets()) ? juce::String (i < (int) presetTable().size() ? presetTable()[(size_t) i].name : analogTable()[(size_t) i - presetTable().size()].name) : juce::String(); }
void SynthoriumProcessor::applyPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPresets())) return;
    const int synth = getPresetSynth (i); if (synth != getSynth()) keep();
    if (synth != constellation)
    {
        const auto& t = analogTable()[(size_t) i - presetTable().size()]; auto plain = [&] (const char* id) { auto* p = apvts.getParameter (id); p->setValueNotifyingHost (p->getDefaultValue()); };
        for (auto* id : analogOrder) plain (id);
        for (auto* id : wayOut) plain (id);
        setTo (apvts, "room", 14); for (const auto& [id, v] : t.set) setTo (apvts, id, v);
        setTo (apvts, "synth", (float) synth); return;
    }
    const auto& t = presetTable()[(size_t) i]; for (auto* id : order) { auto* p = apvts.getParameter (id); p->setValueNotifyingHost (p->getDefaultValue()); }
    chooseVoice (0, find (t.first)); chooseVoice (1, find (t.second)); for (const auto& [id, v] : t.set) setTo (apvts, id, v);
    setTo (apvts, "synth", (float) synth);
}
void SynthoriumProcessor::keep()
{
    auto& k = left[getSynth()]; k.clear(); for (auto* id : order) k.push_back (apvts.getParameter (id)->getValue()); for (auto* id : analogOrder) k.push_back (apvts.getParameter (id)->getValue());
}
void SynthoriumProcessor::chooseSynth (int s)
{
    s = juce::jlimit (0, (int) synthCount - 1, s); if (s == getSynth()) return;
    if (const auto was = left.find (s); was != left.end())
    {
        const auto k = was->second; keep(); size_t n = 0; for (auto* id : order) apvts.getParameter (id)->setValueNotifyingHost (k[n++]); for (auto* id : analogOrder) apvts.getParameter (id)->setValueNotifyingHost (k[n++]);
        setTo (apvts, "synth", (float) s); return;
    }
    for (int i = 0; i < getNumPresets(); ++i) if (getPresetSynth (i) == s) { applyPreset (i); return; }
}
void SynthoriumProcessor::chooseVoice (int slot, int which)
{
    which = juce::jlimit (0, (int) voices().size() - 1, which); setTo (apvts, slot == 0 ? "first" : "second", (float) which);
    if (slot != 0) return;
    const auto& v = voices()[(size_t) which];
    setTo (apvts, "vibspeed", v.vibSpeed); setTo (apvts, "vibdepth", v.vibDepth); setTo (apvts, "vibdelay", v.vibDelay); setTo (apvts, "chorus", v.chorus); setTo (apvts, "room", v.room);
}

juce::AudioProcessorEditor* SynthoriumProcessor::createEditor() { return new SynthoriumEditor (*this); }
void SynthoriumProcessor::getStateInformation (juce::MemoryBlock& dest) { if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest); }
void SynthoriumProcessor::setStateInformation (const void* data, int size) { auto xml = getXmlFromBinary (data, size); if (xml != nullptr && xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml)); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SynthoriumProcessor(); }
