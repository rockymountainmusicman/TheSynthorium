#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace synthorium;

namespace
{
    const char* const order[] = { "first", "second", "mode", "split", "octave", "mix", "detune", "timbre", "timbretouch", "loudtouch", "metal", "bright", "life",
                                  "attack", "decay", "release", "glide", "vibspeed", "vibdepth", "vibdelay", "warmth", "chorus", "room", "level" };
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
    return layout;
}

SynthoriumProcessor::SynthoriumProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "STATE", createLayout())
{
    for (auto* s : order) knobs.push_back (apvts.getRawParameterValue (s));
    sky.prepare (48000);
}

bool SynthoriumProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void SynthoriumProcessor::prepareToPlay (double rate, int) { sky.prepare (rate); }

void SynthoriumProcessor::read()
{
    size_t n = 0; auto next = [&] { return knobs[n++]->load (std::memory_order_relaxed); }; auto& s = now;
    first = (int) next(); second = (int) next(); s.mode = (int) next(); s.splitKey = (int) next(); s.octave = (int) next() - 2; s.mix = next() / 100; s.detune = next();
    s.timbre = next() / 100; s.timbreTouch = next() / 100; s.loudTouch = next() / 100; s.metal = next() / 100; s.bright = next(); s.life = next() / 100;
    s.attack = next() / 1000; s.decay = next() / 100; s.release = next() / 100; s.glide = next() / 1000;
    s.vibSpeed = next(); s.vibDepth = next(); s.vibDelay = next(); s.warmth = next() / 100; s.chorus = next() / 100; s.room = next() / 100; s.level = juce::Decibels::decibelsToGain (next());
}

void SynthoriumProcessor::event (const juce::MidiMessage& m)
{
    if (m.isNoteOn()) sky.noteOn (m.getNoteNumber(), m.getFloatVelocity(), first, second, now);
    else if (m.isNoteOff()) sky.noteOff (m.getNoteNumber());
    else if (m.isSustainPedalOn()) sky.setPedal (true);
    else if (m.isSustainPedalOff()) sky.setPedal (false);
    else if (m.isPitchWheel()) sky.setBend (2.0f * (float) (m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isControllerOfType (1)) sky.setWheel ((float) m.getControllerValue() / 127.0f);
    else if (m.isChannelPressure()) sky.setPressure ((float) m.getChannelPressureValue() / 127.0f);
    else if (m.isAllSoundOff()) sky.panic();
    else if (m.isAllNotesOff()) { sky.setPedal (false); for (int k = 0; k < 128; ++k) sky.noteOff (k); }
}

void SynthoriumProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples(), outs = buffer.getNumChannels(); if (outs == 0 || total == 0) return;
    buffer.clear(); if (panic.exchange (false)) sky.panic();
    keys.processNextMidiBuffer (midi, 0, total, true); read();
    float spare[256]; auto* left = buffer.getWritePointer (0); auto* right = outs > 1 ? buffer.getWritePointer (1) : nullptr;
    auto play = [&] (int at, int end)
    {
        while (at < end)
        {
            const int n = juce::jmin (256, end - at); sky.render (left + at, right != nullptr ? right + at : spare, n, now);
            if (right == nullptr) for (int i = 0; i < n; ++i) left[at + i] = 0.5f * (left[at + i] + spare[i]);
            at += n;
        }
    };
    int at = 0;
    for (const auto m : midi) { const int when = juce::jlimit (at, total, m.samplePosition); play (at, when); at = when; event (m.getMessage()); }
    play (at, total); midi.clear();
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
    int find (const char* name) { const auto& v = voices(); for (size_t i = 0; i < v.size(); ++i) if (juce::String (v[i].name) == name) return (int) i; jassertfalse; return 0; }
    void setTo (juce::AudioProcessorValueTreeState& s, const char* id, float v) { auto* p = s.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); }
}
int SynthoriumProcessor::getNumPresets() const { return (int) presetTable().size(); }
juce::String SynthoriumProcessor::getPresetName (int i) const { return juce::isPositiveAndBelow (i, getNumPresets()) ? juce::String (presetTable()[(size_t) i].name) : juce::String(); }
void SynthoriumProcessor::applyPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPresets())) return;
    const auto& t = presetTable()[(size_t) i]; for (auto* id : order) { auto* p = apvts.getParameter (id); p->setValueNotifyingHost (p->getDefaultValue()); }
    chooseVoice (0, find (t.first)); chooseVoice (1, find (t.second)); for (const auto& [id, v] : t.set) setTo (apvts, id, v);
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
