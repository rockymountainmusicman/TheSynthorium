#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "bookends/BookendsStrip.h"

using namespace synthorium;

namespace
{
    const char* const order[] = { "first", "second", "mode", "split", "octave", "mix", "detune", "timbre", "timbretouch", "loudtouch", "metal", "bright", "life",
                                  "attack", "decay", "release", "glide", "vibspeed", "vibdepth", "vibdelay", "warmth", "chorus", "room", "level" };
    const char* const analogOrder[] = { "a_range", "a_saw", "a_pulse", "a_sub", "a_subshape", "a_noise", "a_width", "a_pwm", "a_pwmfrom", "a_cutoff", "a_res", "a_env", "a_lfofilter", "a_follow", "a_touch",
                                        "a_attack", "a_decay", "a_sustain", "a_release", "a_gate", "a_lforate", "a_lfoshape", "a_lfodelay", "a_vibrato", "a_glide", "a_life", "a_keys", "a_bass", "a_ensemble", "a_arp", "a_arprate",
                                        "a_level2", "a_wave2", "a_range2", "a_fine", "a_cross", "a_sync", "a_pitchenv", "a_slope", "a_fattack", "a_fdecay", "a_fsustain", "a_frelease", "a_span", "a_stack", "a_spread", "a_places" };
    const std::vector<juce::String>& duoOrder()
    {
        static const auto ids = [] { std::vector<juce::String> v; for (const char* h : { "d1_", "d2_" }) { v.push_back (juce::String (h) + "feet"); for (const auto& b : halfBars()) v.push_back (juce::String (h) + b.id); } v.push_back ("d_shape"); for (const auto& b : wholeBars()) v.push_back (juce::String ("d_") + b.id); return v; }();
        return ids;
    }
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
    list ("synth", "Synth", { SynthoriumProcessor::getSynthName (0), SynthoriumProcessor::getSynthName (1), SynthoriumProcessor::getSynthName (2), SynthoriumProcessor::getSynthName (3), SynthoriumProcessor::getSynthName (4), SynthoriumProcessor::getSynthName (5) }, constellation);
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
    // the Vulcan's stacks
    list ("a_stack", "Stack", { "Eight Notes", "Two on Each", "Four on Each", "All on One" }, 0); knob ("a_spread", "Spread", 0, 60, 0.5f, 10, 15); knob ("a_places", "Width", 0, 100, 1, 45);
    // the Solstice's drawbars
    auto bar = [&] (const juce::String& before, const juce::String& says, const Bar& b) { R r (b.lo, b.hi, b.step); if (b.centre > 0) r.setSkewForCentre (b.centre); layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { before + b.id, 1 }, says + b.name, r, b.def)); };
    for (int h = 1; h < 3; ++h) { const juce::String n (h); layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "d" + n + "_feet", 1 }, "Half " + n + " Range", juce::StringArray { "16'", "8'", "5 1/3'", "4'", "2 2/3'", "2'" }, 1)); for (const auto& b : halfBars()) bar ("d" + n + "_", "Half " + n + " ", b); }
    list ("d_shape", "Slow Wave Shape", { "Sine", "Falling", "Rising", "Square", "Random" }, 0); for (const auto& b : wholeBars()) bar ("d_", "", b);
    // for all of them. Not in any of the lists above, so no preset touches it
    layout.add (std::make_unique<juce::AudioParameterInt> (id ("transpose"), "Transpose", -12, 12, 0, juce::AudioParameterIntAttributes().withLabel ("st").withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + juce::String (v); })));
    return layout;
}

SynthoriumProcessor::SynthoriumProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), juce::Thread ("Synthorium"), apvts (*this, nullptr, "STATE", umberfield::Bookends::with (createLayout()))
{
    for (auto* s : order) knobs.push_back (apvts.getRawParameterValue (s));
    for (auto* s : analogOrder) dials.push_back (apvts.getRawParameterValue (s));
    for (const auto& s : duoOrder()) bars.push_back (apvts.getRawParameterValue (s));
    duo.prepare (48000); which = apvts.getRawParameterValue ("synth"); shift = apvts.getRawParameterValue ("transpose"); soundsAs.fill (-1); sky.prepare (48000); analog.prepare (48000);
}
SynthoriumProcessor::~SynthoriumProcessor() { stopThread (4000); }
juce::String SynthoriumProcessor::getSynthName (int i) { static const char* const n[] { "Constellation '82", "Comet '82", "Aurora '84", "Meridian '81", "Solstice '77", "Vulcan '80" }; return n[juce::jlimit (0, (int) synthCount - 1, i)]; }

bool SynthoriumProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void SynthoriumProcessor::prepareToPlay (double rate, int) { bookends.prepare (rate); if (! isThreadRunning()) startThread (juce::Thread::Priority::normal); box.prepare (rate); both.ensureSize (4096); mine.ensureSize (4096); moved.ensureSize (4096); sky.prepare (rate); analog.prepare (rate); duo.prepare (rate); playing = getSynth(); lastPeak = 0; }
void SynthoriumProcessor::run()
{
    while (! threadShouldExit())
    {
        const bool done = recordDone.exchange (false); writeDown(); if (done) keepTake();
        { std::shared_ptr<const Performance> old; const juce::SpinLock::ScopedLockType sl (handLock); if (! nextIsNew) std::swap (old, nextPerformance); }
        wait (15);
    }
}
void SynthoriumProcessor::silence() { sky.panic(); analog.panic(); duo.panic(); lastPeak = 0; }
void SynthoriumProcessor::render (float* l, float* r, int n) { if (playing == constellation) sky.render (l, r, n, now); else if (playing == solstice) duo.render (l, r, n, nowDuo); else analog.render (l, r, n, nowAnalog); }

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
    a.fine = dial(); a.cross = dial() / 100; a.sync = dial() > 0.5f; a.pitchEnvelope = dial(); a.gentle = dial() > 0.5f; a.fAttack = dial() / 1000; a.fDecay = dial() / 1000; a.fSustain = dial() / 100; a.fRelease = dial() / 1000; a.span = 1 + (int) dial(); const int pile = (int) dial(); a.spread = dial(); a.places = dial() / 100; a.wide = a.open = playing == vulcan; a.stack = 1;
    a.two = playing == meridian || a.wide; a.notes = a.two ? 8 : 6; if (a.wide) { a.unison = pile == 3; a.notes = pile == 3 ? 16 : pile == 2 ? 4 : 8; a.stack = pile == 1 ? 2 : pile == 2 ? 4 : 1; } if (a.two) a.ensemble = 0; else { a.gentle = false; a.span = 1; }
    a.bpm = performance->tempos[rolling ? songTempo : 0].bpm; a.playing = rolling; if (rolling) a.beat = songBeat;         // our own song's tempo, unless there is a DAW
    if (auto* head = getPlayHead()) if (const auto pos = head->getPosition()) { if (const auto b = pos->getBpm(); b && *b > 1) { a.bpm = *b; if (! rolling) a.playing = false; } if (const auto q = pos->getPpqPosition(); q && pos->getIsPlaying()) { a.playing = true; a.beat = *q; } }
    n = 0; auto pull = [&] { return bars[n++]->load (std::memory_order_relaxed); }; auto& d = nowDuo; static_cast<Finish&> (d) = s; d.unison = special;
    for (auto& h : d.half)
    {
        h.feet = (int) pull(); h.saw = pull() / 100; h.square = pull() / 100; h.noise = pull() / 100; h.sine = pull() / 100; h.width = pull() / 100; h.motion = pull() / 100; h.motionSpeed = pull(); h.high = pull(); h.highRing = pull() / 100; h.low = pull(); h.lowRing = pull() / 100;
        h.start = pull(); h.peak = pull(); h.fRise = pull() / 1000; h.fFall = pull() / 1000; h.fLetGo = pull() / 1000; h.rise = pull() / 1000; h.fall = pull() / 1000; h.hold = pull() / 100; h.letGo = pull() / 1000; h.level = pull() / 100;
    }
    d.shape = (int) pull(); d.mix = pull() / 100; d.detune = pull(); d.bright = pull(); d.ring = pull() / 100; d.speed = pull(); d.toPitch = pull(); d.toFilter = pull() / 100; d.toLoud = pull() / 100;
    d.ringSpeed = pull(); d.ringDepth = pull() / 100; d.ringRise = pull() / 1000; d.ringFall = pull() / 1000; d.touchBright = pull() / 100; d.touchLoud = pull() / 100; d.pressBright = pull() / 100; d.pressVibrato = pull() / 100; d.scoop = pull() / 100; d.glide = pull() / 1000; d.life = pull() / 100;
    if (speed == 6) { a.arpStep = a.bpm / 60 / a.lfoRate; a.playing = false; } else a.arpStep = steps[speed];
}

void SynthoriumProcessor::event (const juce::MidiMessage& m)
{
    const bool stars = playing == constellation, both = playing == solstice; const int key = m.getNoteNumber(); auto all = [&] (auto&& f) { f (sky); f (analog); f (duo); };
    auto letGo = [&] (int k) { if (stars) sky.noteOff (k); else if (both) duo.noteOff (k, nowDuo); else analog.noteOff (k, nowAnalog); };
    if (m.isNoteOn()) { const float touch = m.getFloatVelocity(); if (stars) sky.noteOn (key, touch, first, second, now); else if (both) duo.noteOn (key, touch, nowDuo); else analog.noteOn (key, touch, nowAnalog); }
    else if (m.isNoteOff()) letGo (key);
    else if (m.isAftertouch()) duo.setKeyPressure (key, (float) m.getAfterTouchValue() / 127.0f);
    else if (m.isSustainPedalOn() || m.isSustainPedalOff()) all ([&] (auto& s) { s.setPedal (m.isSustainPedalOn()); });
    else if (m.isPitchWheel()) all ([&] (auto& s) { s.setBend (2.0f * (float) (m.getPitchWheelValue() - 8192) / 8192.0f); });
    else if (m.isControllerOfType (1)) all ([&] (auto& s) { s.setWheel ((float) m.getControllerValue() / 127.0f); });
    else if (m.isChannelPressure()) all ([&] (auto& s) { s.setPressure ((float) m.getChannelPressureValue() / 127.0f); });
    else if (m.isAllSoundOff()) silence();
    else if (m.isAllNotesOff()) { all ([] (auto& s) { s.setPedal (false); }); for (int k = 0; k < 128; ++k) letGo (k); }
}

void SynthoriumProcessor::transpose (juce::MidiBuffer& played)
{
    const int by = juce::roundToInt (shift->load()); moved.clear();
    auto release = [&] (int key, juce::MidiMessage m, int when)
    {
        const int note = std::exchange (soundsAs[(size_t) key], -1); if (note < 0 || std::find (soundsAs.begin(), soundsAs.end(), note) != soundsAs.end()) return;     // another key still holds it
        m.setNoteNumber (note); moved.addEvent (m, when);
    };
    for (const auto e : played)
    {
        auto m = e.getMessage(); const int key = m.getNoteNumber(), when = e.samplePosition;
        if (m.isNoteOn()) { release (key, juce::MidiMessage::noteOff (m.getChannel(), key), when); if (juce::isPositiveAndBelow (key + by, 128)) { soundsAs[(size_t) key] = key + by; m.setNoteNumber (key + by); moved.addEvent (m, when); } }
        else if (m.isNoteOff()) release (key, m, when);
        else if (m.isAftertouch()) { if (soundsAs[(size_t) key] >= 0) moved.addEvent (juce::MidiMessage::aftertouchChange (m.getChannel(), soundsAs[(size_t) key], m.getAfterTouchValue()), when); }
        else { if (m.isAllNotesOff() || m.isAllSoundOff()) soundsAs.fill (-1); moved.addEvent (m, when); }
    }
    played.swapWith (moved);
}

// ---------------------------------------------------------------- the song. It presses the same keys you do, so they move on the panel too
void SynthoriumProcessor::setSong (Song fresh, bool isNew)
{
    if (isNew) { songWanted = false; songFrom = 0; songAt = 0; }
    std::shared_ptr<const Performance> made = std::make_shared<const Performance> (fresh);
    { const juce::ScopedLock sl (songLock); song = std::move (fresh); }
    { const juce::SpinLock::ScopedLockType sl (handLock); std::swap (nextPerformance, made); nextIsNew = true; }     // whatever was there is freed out here
    ++songVersion;
}

void SynthoriumProcessor::letGo (juce::MidiBuffer& out)
{
    using M = juce::MidiMessage;
    out.addEvent (M::controllerEvent (1, 64, 0), 0); out.addEvent (M::pitchWheel (1, 8192), 0); out.addEvent (M::controllerEvent (1, 1, 0), 0); out.addEvent (M::channelPressureChange (1, 0), 0);
    for (int k = 0; k < 128; ++k) if (std::exchange (songHolds[(size_t) k], false)) out.addEvent (M::noteOff (1, k), 0);
}

void SynthoriumProcessor::findPlace (juce::MidiBuffer& out, double beat)
{
    const auto& e = performance->events; songBeat = beat; songTempo = 0; songNext = 0; const juce::MidiMessage *pedal = nullptr, *bend = nullptr, *wheel = nullptr, *press = nullptr;
    for (; songNext < e.size() && e[songNext].beat < beat; ++songNext) { const auto& m = e[songNext].message; if (m.isPitchWheel()) bend = &m; else if (m.isControllerOfType (64)) pedal = &m; else if (m.isChannelPressure()) press = &m; else if (m.isController()) wheel = &m; }
    for (auto* m : { pedal, bend, wheel, press }) if (m != nullptr) out.addEvent (*m, 0);
}

void SynthoriumProcessor::turnSong (juce::MidiBuffer& out, int samples)
{
    bool edited = false;
    if (const juce::SpinLock::ScopedTryLockType sl (handLock); sl.isLocked() && nextIsNew) { std::swap (performance, nextPerformance); nextIsNew = false; edited = true; }
    clock.look (getPlayHead()); const bool alone = recording && ! alongside;                       // a take that was begun without the DAW is left in peace
    if (clock.started && ! alone) songWanted = true; else if (clock.stopped && ! alone) songWanted = false;
    const bool want = songWanted.load(), moved = songMoved.exchange (false);
    if (want && recordWanted.exchange (false))
    {
        if (recording.exchange (false)) { recordEnd = songBeat; recordDone = true; }
        letGo (out); rolling = true; recording = true; alongside = clock.playing;
        if (alongside) { recordFrom = barOf (clock.beat); findPlace (out, clock.beat); }       // the DAW is running: straight in, at its place
        else { recordFrom = songFrom.load(); findPlace (out, songFrom.load() - countIn.load()); }
    }
    else if (want && ! rolling) { rolling = true; const double from = songFrom.load(); findPlace (out, clock.playing ? clock.beat : from > 0 ? from : -0.3); }
    else if (! want && rolling) { rolling = false; letGo (out); if (recording) { recordEnd = songBeat; recordDone = true; recording = false; } }
    else if (rolling && (moved || edited)) { letGo (out); findPlace (out, moved && ! recording ? songFrom.load() : songBeat); }
    if (! rolling) return;
    const bool follows = clock.playing && ! (recording && ! alongside);
    if (follows && std::abs (clock.beat - songBeat) > juce::jmax (0.1, 1.5 * samples * clock.bpm / 60 / getSampleRate())) { letGo (out); findPlace (out, clock.beat); if (recording) recordFrom = juce::jmin (recordFrom.load(), barOf (clock.beat)); }      // the DAW jumped, or went round its loop
    const double steady = ! clock.there ? 0.0 : ! follows ? clock.bpm / 60 / getSampleRate() : juce::jmax (1.0e-9, (clock.beat + samples * clock.bpm / 60 / getSampleRate() - songBeat) / samples);      // up to exactly where the DAW will be

    const auto& e = performance->events; const auto& t = performance->tempos;
    for (double at = 0;;)
    {
        while (songTempo + 1 < t.size() && t[songTempo + 1].beat <= songBeat) ++songTempo;
        const double perSample = steady > 0 ? steady : t[songTempo].bpm / 60 / getSampleRate(), whole = songBeat + (samples - at) * perSample; const bool change = steady <= 0 && songTempo + 1 < t.size() && t[songTempo + 1].beat < whole;
        const double end = change ? t[songTempo + 1].beat : whole;
        for (; songNext < e.size() && e[songNext].beat < end; ++songNext)
        {
            const auto& m = e[songNext].message; if (m.isNoteOnOrOff()) { auto& holds = songHolds[(size_t) m.getNoteNumber()]; if (m.isNoteOff() && ! holds) continue; holds = m.isNoteOn(); }
            out.addEvent (m, juce::jlimit (0, samples - 1, (int) (at + (e[songNext].beat - songBeat) / perSample)));
        }
        if (at <= 0 && recording) capture (mine, songBeat, perSample);
        strike (songBeat, end, at, perSample); at += (end - songBeat) / perSample; songBeat = end; if (! change) break;
    }
    songAt = juce::jmax (0.0, songBeat); if (songBeat > performance->end && ! follows && ! recording && ! performance->empty) { rolling = false; songWanted = false; songFrom = 0; songAt = 0; letGo (out); }
}

// ---------------------------------------------------------------- the rhythm box and the recorder
void SynthoriumProcessor::strike (double from, double to, double at, double perSample)
{
    auto put = [&] (double when, Drum drum, float touch) { if (numHits < (int) hits.size()) hits[(size_t) numHits++] = { juce::jmax (0, (int) (at + (when - from) / perSample)), drum, touch }; };
    auto each = [&] (double step, double origin, auto&& what) { const auto end = (juce::int64) std::ceil ((to - origin) / step - 1.0e-9); for (auto k = (juce::int64) std::ceil ((from - origin) / step - 1.0e-9); k < end; ++k) what (k, origin + (double) k * step); };
    const auto& b = beats()[(size_t) juce::jlimit (0, (int) beats().size() - 1, beat.load())]; const double start = recordFrom.load(); const bool rec = recording.load(), some = beat.load() > 0;
    const double swing = b.perBeat == 3 ? 0.0 : (double) beatSwing.load();              // the ones in threes swing already
    if (some) for (auto k = (juce::int64) std::floor (from * b.perBeat) - 1; k <= (juce::int64) std::ceil (to * b.perBeat) + 1; ++k)
    {
        const double when = swung ((double) k / b.perBeat, swing); if (when < from - 1.0e-9 || when >= to - 1.0e-9) continue;
        if (when < (rec ? start : 0.0) - 1.0e-6) continue; const auto i = (size_t) (k % b.length());
        for (const auto& l : b.lines) if (l.steps != nullptr && l.steps[i] > '0') put (when, l.drum, (float) (l.steps[i] - '0') / 9.0f);
    }
    if (rec) { const double bar = countIn.load(); each (1, start, [&] (juce::int64 k, double when) { if (k >= 0 && (some || ! click.load())) return; const double q = std::fmod ((double) k, bar); put (when, std::abs (q) < 0.01 ? clickHigh : clickLow, 0.9f); }); }
}

void SynthoriumProcessor::capture (const juce::MidiBuffer& from, double beatNow, double perSample)
{
    for (const auto m : from) if (m.numBytes == 3 || m.numBytes == 2)
        if (const auto w = playedFifo.write (1); w.blockSize1 > 0) { auto& p = played[(size_t) w.startIndex1]; p.size = m.numBytes; p.beat = beatNow + m.samplePosition * perSample; for (int i = 0; i < 3; ++i) p.bytes[i] = i < m.numBytes ? m.data[i] : (juce::uint8) 0; }
}

void SynthoriumProcessor::record()
{
    auto now = getSong(); if (const int bar = beats()[(size_t) beat.load()].beats; beat > 0 && now.notes.empty() && juce::roundToInt (now.barLength (0)) != bar) { now.setBar (bar); setSong (now, false); }        // a waltz is counted in with three
    countIn = now.barLength (startsFrom()); recordWanted = true; songWanted = true;
}

void SynthoriumProcessor::writeDown()
{
    const juce::ScopedLock sl (songLock); const double start = recordFrom.load();
    for (;;)
    {
        const auto r = playedFifo.read (1); if (r.blockSize1 == 0) return;
        const auto& p = played[(size_t) r.startIndex1]; const juce::MidiMessage m (p.bytes, p.size);
        if (m.isNoteOnOrOff())
        {   // length 0: the key is still down
            for (auto& n : take) if (n.key == m.getNoteNumber() && n.length <= 0) n.length = juce::jmax (0.03, p.beat - n.at);
            if (m.isNoteOn() && p.beat > start - 0.3) take.push_back ({ juce::jmax (start, p.beat), 0, m.getNoteNumber(), m.getFloatVelocity(), 0, 1 });          // a first note that came a little early counts
        }
        else if ((m.isController() || m.isPitchWheel() || m.isChannelPressure() || m.isAftertouch()) && p.beat > start - 0.3) takeExtras.push_back ({ juce::jmax (start, p.beat), 0, m });
    }
}

void SynthoriumProcessor::keepTake()
{
    auto s = getSong(); bool some = false;
    {
        const juce::ScopedLock sl (songLock); const double end = recordEnd.load(); some = ! take.empty();
        if (some)
        {
            if (const double led = clock.tempo(); led > 0 && s.notes.empty()) s.setTempo (juce::jlimit (20.0, 300.0, led)); s.written = nullptr;
            const int track = s.tracks > 1 ? s.tracks++ : 0, channel = s.notes.empty() || track > 0 ? 1 : s.notes.front().channel;             // a song with several tracks gets one more
            for (auto n : take) { if (n.length <= 0) n.length = juce::jmax (0.03, end - n.at); n.track = track; n.channel = channel; s.notes.push_back (n); }
            for (auto e : takeExtras) { e.track = track; e.message.setChannel (channel); s.extras.push_back (e); }
        }
        take.clear(); takeExtras.clear();
    }
    if (some) { s.untouched = false; recordedVersion = songVersion.load() + 1; setSong (std::move (s), false); }
}

void SynthoriumProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const auto bookended = bookends.around (buffer);
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples(), outs = buffer.getNumChannels(); if (outs == 0 || total == 0) return;
    buffer.clear(); if (panic.exchange (false)) silence();
    const int wanted = getSynth(); const bool leaving = wanted != playing && lastPeak > 1e-5f; if (wanted != playing && ! leaving) { silence(); playing = wanted; }        // a synth that is still heard fades out first
    mine.clear(); mine.addEvents (midi, 0, total, 0); keys.processNextMidiBuffer (mine, 0, total, true);         // what you play, on a keyboard or on the panel. The panel shows the keys you press
    transpose (mine);
    both.clear(); numHits = 0; turnSong (both, total); for (const auto m : both) keys.processNextMidiEvent (m.getMessage()); both.addEvents (mine, 0, total, 0);
    if (! leaving) read(); const double startBeat = nowAnalog.beat;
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
    for (const auto m : both) { const int when = juce::jlimit (at, total, m.samplePosition); play (at, when); at = when; event (m.getMessage()); }
    play (at, total); midi.clear();
    if (leaving) { buffer.applyGainRamp (0, total, 1, 0); silence(); playing = wanted; } else lastPeak = juce::jmax (lastPeak * 0.5f, buffer.getMagnitude (0, total));
    for (int i = 0; i < numHits; ++i) box.hit (hits[(size_t) i].drum, hits[(size_t) i].touch, hits[(size_t) i].when);
    const float loud = beatLevel.load(); for (int q = 0; q < total; q += 256) { const int n = juce::jmin (256, total - q); juce::FloatVectorOperations::clear (spare, 256); box.render (left + q, right != nullptr ? right + q : spare, n, loud); }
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
        for (const auto& id : duoOrder()) plain (id.toRawUTF8());
        setTo (apvts, "room", 14); for (const auto& [id, v] : t.set) setTo (apvts, id, v);
        setTo (apvts, "synth", (float) synth); return;
    }
    const auto& t = presetTable()[(size_t) i]; for (auto* id : order) { auto* p = apvts.getParameter (id); p->setValueNotifyingHost (p->getDefaultValue()); }
    chooseVoice (0, find (t.first)); chooseVoice (1, find (t.second)); for (const auto& [id, v] : t.set) setTo (apvts, id, v);
    setTo (apvts, "synth", (float) synth);
}
void SynthoriumProcessor::keep()
{
    auto& k = left[getSynth()]; k.clear(); for (auto* id : order) k.push_back (apvts.getParameter (id)->getValue()); for (auto* id : analogOrder) k.push_back (apvts.getParameter (id)->getValue()); for (const auto& id : duoOrder()) k.push_back (apvts.getParameter (id)->getValue());
}
void SynthoriumProcessor::chooseSynth (int s)
{
    s = juce::jlimit (0, (int) synthCount - 1, s); if (s == getSynth()) return;
    if (const auto was = left.find (s); was != left.end())
    {
        const auto k = was->second; keep(); size_t n = 0; for (auto* id : order) apvts.getParameter (id)->setValueNotifyingHost (k[n++]); for (auto* id : analogOrder) apvts.getParameter (id)->setValueNotifyingHost (k[n++]); for (const auto& id : duoOrder()) apvts.getParameter (id)->setValueNotifyingHost (k[n++]);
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

SynthoriumEditor* SynthoriumProcessor::createPanel() { return new SynthoriumEditor (*this); }
juce::AudioProcessorEditor* SynthoriumProcessor::createEditor() { return umberfield::withBookends (createPanel(), apvts); }
void SynthoriumProcessor::getStateInformation (juce::MemoryBlock& dest)
{   // the song goes with the session. Saved presets leave it out (UserPresets.h)
    auto xml = apvts.copyState().createXml(); if (xml == nullptr) return; const auto now = getSong();
    xml->setAttribute ("song", now.untouched ? juce::String() : now.toText()); xml->setAttribute ("songName", now.name);
    xml->setAttribute ("songBeat", beat.load()); xml->setAttribute ("songBeatLevel", beatLevel.load()); xml->setAttribute ("songSwing", beatSwing.load()); xml->setAttribute ("songClick", click.load()); xml->setAttribute ("songSync", clock.on.load()); xml->setAttribute ("songScore", showScore.load()); if (now.written != nullptr) xml->setAttribute ("songWritten", score::packed (now));
    copyXmlToBinary (*xml, dest);
}
void SynthoriumProcessor::setStateInformation (const void* data, int size)
{
    bookends.off();   // songs from before Bookends open without it
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    if (xml->hasAttribute ("song"))
    {
        Song s; const auto text = xml->getStringAttribute ("song");
        if (text.isEmpty()) { if (! getSong().untouched) setSong (Song::empty(), true); }
        else if (Song::fromText (text, xml->getStringAttribute ("songName"), s)) { score::unpack (xml->getStringAttribute ("songWritten"), s); setSong (std::move (s), true); }
        beat = juce::jlimit (0, (int) beats().size() - 1, xml->getIntAttribute ("songBeat")); beatLevel = juce::jlimit (0.0f, 1.0f, (float) xml->getDoubleAttribute ("songBeatLevel", 0.7)); beatSwing = juce::jlimit (0.0f, 1.0f, (float) xml->getDoubleAttribute ("songSwing")); click = xml->getBoolAttribute ("songClick", true); clock.on = xml->getBoolAttribute ("songSync"); showScore = xml->getBoolAttribute ("songScore");
        for (auto* a : { "song", "songName", "songBeat", "songBeatLevel", "songSwing", "songClick", "songSync", "songScore", "songWritten" }) xml->removeAttribute (a);
    }
    else                                                            // a preset: Transpose stays as you set it
    { if (auto* was = xml->getChildByAttribute ("id", "transpose")) xml->removeChildElement (was, true); auto* t = xml->createNewChildElement ("PARAM"); t->setAttribute ("id", "transpose"); t->setAttribute ("value", shift->load()); }
    if (xml->getChildByAttribute ("id", "transpose") == nullptr) { auto* t = xml->createNewChildElement ("PARAM"); t->setAttribute ("id", "transpose"); t->setAttribute ("value", 0); }       // a session from before there was one
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SynthoriumProcessor(); }
