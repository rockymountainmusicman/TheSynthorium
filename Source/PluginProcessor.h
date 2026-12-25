#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/Analog.h"
#include "dsp/Sky.h"
#include <map>

// The Synthorium: classic synthesizers without samples. The Constellation '82 is dsp/Sky.h with the voices of
// dsp/Voices.h; the Comet '82, the Aurora '84 and the Meridian '81 are dsp/Analog.h. One plays at a time, and only that one costs anything.
enum Synth { constellation, comet, aurora, meridian, synthCount };

class SynthoriumProcessor final : public juce::AudioProcessor
{
public:
    SynthoriumProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void reset() override { panic = true; }

    juce::AudioProcessorEditor* createEditor() override;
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
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    int getNumPresets() const;
    juce::String getPresetName (int index) const;
    int getPresetSynth (int index) const;
    void applyPreset (int index);
    int getSynth() const { return (int) which->load(); }
    static juce::String getSynthName (int);
    void chooseSynth (int);                                         // from the panel: every synth is found again as it was left
    void chooseVoice (int slot, int which);                         // from the panel: the first voice brings its usual vibrato, chorus and room along

    juce::MidiKeyboardState keys;
    const synthorium::Sky& getSky() const { return sky; }           // the picture reads what is sounding, nothing else
    const synthorium::Analog& getAnalog() const { return analog; }

private:
    void event (const juce::MidiMessage&);
    void read();

    void render (float* left, float* right, int n);
    void silence();
    void keep();

    std::vector<std::atomic<float>*> knobs, dials; std::atomic<float>* which = nullptr; std::map<int, std::vector<float>> left;       // left: how each synth was left
    synthorium::Analog analog; synthorium::AnalogSettings nowAnalog; int playing = 0; float lastPeak = 0;
    synthorium::Sky sky; synthorium::Settings now; int first = 0, second = 0;
    std::atomic<bool> panic { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthoriumProcessor)
};
