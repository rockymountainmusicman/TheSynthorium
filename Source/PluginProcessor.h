#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/Sky.h"

// The Synthorium: classic synthesizers without samples. The first is the Constellation '82; its engine is dsp/Sky.h and its voices are dsp/Voices.h.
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
    void applyPreset (int index);
    void chooseVoice (int slot, int which);                         // from the panel: the first voice brings its usual vibrato, chorus and room along

    juce::MidiKeyboardState keys;
    const synthorium::Sky& getSky() const { return sky; }           // the picture reads the stars, nothing else

private:
    void event (const juce::MidiMessage&);
    void read();

    std::vector<std::atomic<float>*> knobs;
    synthorium::Sky sky; synthorium::Settings now; int first = 0, second = 0;
    std::atomic<bool> panic { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthoriumProcessor)
};
