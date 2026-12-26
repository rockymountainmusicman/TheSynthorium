#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/Analog.h"
#include "dsp/Duo.h"
#include "dsp/Sky.h"
#include "dsp/RhythmBox.h"
#include "SolsticeBars.h"
#include "Song.h"
#include "HostClock.h"
#include <map>
#include "bookends/Bookends.h"

// The Synthorium: classic synthesizers without samples. The Constellation '82 is dsp/Sky.h with the voices of
// dsp/Voices.h; the Comet '82, the Aurora '84, the Meridian '81 and the Vulcan '80 are dsp/Analog.h; the Solstice '77 is dsp/Duo.h. One plays at a time, and only that one costs anything.
enum Synth { constellation, comet, aurora, meridian, solstice, vulcan, synthCount };

class SynthoriumProcessor final : public juce::AudioProcessor, private juce::Thread
{
public:
    SynthoriumProcessor();
    ~SynthoriumProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void reset() override { panic = true; }

    juce::AudioProcessorEditor* createEditor() override;
    class SynthoriumEditor* createPanel();                     // the instrument's own panel, without the Bookends strip
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "The Synthorium"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    umberfield::Bookends bookends { *this, apvts, umberfield::Bookends::Place::behind };   // the pedal's booster and Fetzer Valve, after the instrument
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    int getNumPresets() const;
    juce::String getPresetName (int index) const;
    int getPresetSynth (int index) const;
    void applyPreset (int index);
    int getSynth() const { return (int) which->load(); }
    static juce::String getSynthName (int);
    void chooseSynth (int);                                         // from the panel: every synth is found again as it was left
    void chooseVoice (int slot, int which);                         // from the panel: the first voice brings its usual vibrato, chorus and room along

    // the song: a MIDI file, or what you played. It plays on whichever synth is chosen
    void playSong (bool start) { songWanted = start; }
    bool isSongPlaying() const { return songWanted.load(); }
    void playFrom (double beat) { songFrom = juce::jmax (0.0, beat); songMoved = true; }    // where it starts, and where it goes on when it is playing
    void record();                                                  // one bar counted in, then everything you play goes into the song until it stops
    bool isRecording() const { return recordWanted.load() || recording.load(); }
    std::vector<synthorium::Note> getTake() const { const juce::ScopedLock sl (songLock); return take; }    // what has been recorded so far
    int getRecordedVersion() const { return recordedVersion.load(); }                                       // the song version that a recording made
    std::atomic<int> beat { 0 }; std::atomic<float> beatLevel { 0.7f }, beatSwing { 0.0f }; std::atomic<bool> click { true }, showScore { false }; HostClock clock;   // the rhythm box, and the click while recording
    double startsFrom() const { return songFrom.load(); }
    double songPosition() const { return songAt.load(); }           // in quarter notes
    synthorium::Song getSong() const { const juce::ScopedLock sl (songLock); return song; }
    int getSongVersion() const { return songVersion.load(); }
    void setSong (synthorium::Song, bool isNew);                    // isNew: another song, so stop and begin at the beginning

    juce::MidiKeyboardState keys;
    const synthorium::Sky& getSky() const { return sky; }           // the picture reads what is sounding, nothing else
    const synthorium::Duo& getDuo() const { return duo; }
    const synthorium::Analog& getAnalog() const { return analog; }

private:
    void run() override;                                            // puts recordings together and frees old songs, away from the audio thread
    void event (const juce::MidiMessage&);
    void read();
    void transpose (juce::MidiBuffer&);                             // moves what you play, and lets every key go where it began
    void turnSong (juce::MidiBuffer&, int samples);
    void letGo (juce::MidiBuffer&);
    void findPlace (juce::MidiBuffer&, double beat); double barOf (double b) const { const double bar = juce::jmax (1.0, countIn.load()); return juce::jmax (0.0, std::floor (b / bar) * bar); }
    void strike (double from, double to, double at, double perSample);
    void capture (const juce::MidiBuffer&, double beat, double perSample);
    void writeDown();
    void keepTake();

    void render (float* left, float* right, int n);
    void silence();
    void keep();

    std::vector<std::atomic<float>*> knobs, dials, bars; synthorium::Duo duo; synthorium::DuoSettings nowDuo; std::atomic<float>* which = nullptr; std::map<int, std::vector<float>> left;       // left: how each synth was left
    synthorium::Analog analog; synthorium::AnalogSettings nowAnalog; int playing = 0; float lastPeak = 0;
    synthorium::Sky sky; synthorium::Settings now; int first = 0, second = 0;
    std::atomic<bool> panic { false };

    synthorium::Song song { synthorium::Song::empty() }; juce::CriticalSection songLock; std::atomic<int> songVersion { 0 };       // never touched by the audio thread
    juce::SpinLock handLock; std::shared_ptr<const synthorium::Performance> performance { std::make_shared<const synthorium::Performance> (song) }, nextPerformance; bool nextIsNew = false;     // nextPerformance changes hands under handLock, which the audio thread only ever tries
    std::atomic<bool> songWanted { false }, songMoved { false }; std::atomic<double> songFrom { 0 }, songAt { 0 };
    bool rolling = false, alongside = false; double songBeat = 0; size_t songNext = 0, songTempo = 0; std::array<bool, 128> songHolds {};

    // recording: the audio thread writes down what is played, the background thread makes notes of it
    struct Played { double beat; int size; juce::uint8 bytes[3]; }; juce::AbstractFifo playedFifo { 4096 }; std::array<Played, 4096> played {};
    std::atomic<bool> recordWanted { false }, recording { false }, recordDone { false }; std::atomic<double> countIn { 4 }, recordEnd { 0 }, recordFrom { 0 }; std::atomic<int> recordedVersion { -1 };
    std::vector<synthorium::Note> take; std::vector<synthorium::Song::Extra> takeExtras;             // under songLock
    synthorium::RhythmBox box; struct Hit { int when; synthorium::Drum drum; float touch; }; std::array<Hit, 64> hits {}; int numHits = 0;
    juce::MidiBuffer mine, moved, both; std::atomic<float>* shift = nullptr; std::array<int, 128> soundsAs {};      // soundsAs: the note that every key you hold started, or -1

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthoriumProcessor)
};
