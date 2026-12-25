#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "UserPresets.h"

// The face of The Synthorium: a 1930s planetarium. Every star under the dome is one oscillator that is sounding: low notes on the left, high ones on
// the right, and brighter when louder. Lines join the stars of one note into its constellation. The dome is only drawn anew while something sounds.
namespace synthorium
{
struct Fonts
{
    juce::Typeface::Ptr title, label;
    Fonts();
    static juce::Font of (const juce::Typeface::Ptr& t, float h) { return juce::Font (juce::FontOptions (t).withHeight (h)); }
};

struct Look final : public juce::LookAndFeel_V4
{
    explicit Look (const Fonts&);
    juce::Font getComboBoxFont (juce::ComboBox&) override               { return Fonts::of (fonts.label, 16.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override      { return Fonts::of (fonts.label, 15.5f); }
    juce::Font getLabelFont (juce::Label&) override                     { return Fonts::of (fonts.label, 16.0f); }
    juce::Font getPopupMenuFont() override                              { return Fonts::of (fonts.label, 17.0f); }
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override { l.setBounds (8, 2, b.getWidth() - 32, b.getHeight() - 2); l.setFont (getComboBoxFont (b)); }
    const Fonts& fonts;
};

class Knob final : public juce::Slider
{
public:
    Knob (const juce::String& name, const juce::String& help, float diameter, const Fonts&);
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    void mouseEnter (const juce::MouseEvent& e) override { over = true;  repaint(); juce::Slider::mouseEnter (e); }
    void mouseExit (const juce::MouseEvent& e) override  { over = false; repaint(); juce::Slider::mouseExit (e); }
    void placeAt (float cx, float cy);
    struct Tone { juce::Colour light, dark, face; }; void setTone (const Tone& t) { tone = t; repaint(); }
private:
    Tone tone;
    juce::Point<float> centre() const { return { (float) getWidth() * 0.5f, d * 0.5f + 9.0f }; }
    const float d; const Fonts& fonts; bool over = false;
};

class Dome final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Dome (const Sky&);
    void paint (juce::Graphics&) override;
    void move();
private:
    struct Lit { float hz, level; }; const Sky& sky; std::vector<Lit> lit; juce::Image still; float stillScale = 0; bool dark = true;       // still: everything that does not move
    void paintStill (juce::Graphics&);
    juce::Point<float> place (float hz, float level) const;
};

// what is seen through the window of the Comet, the Aurora and the Meridian. A comet, a curtain of light or a searchlight for every note: sideways by its pitch, longer when the filter opens
class Vista final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Vista (const Analog& a) : analog (a) {}
    void paint (juce::Graphics&) override;
    void show (int synth);
    void move();
private:
    struct Lit { float hz, cutoff, level; }; const Analog& analog; std::array<Lit, (size_t) Analog::cards> lit {}; juce::Image still; float stillScale = 0; bool dark = true, polar = false, city = false;
    void paintStill (juce::Graphics&);
};

class Keys final : public juce::MidiKeyboardComponent, public juce::SettableTooltipClient
{
public:
    Keys (juce::MidiKeyboardState&, const Fonts&);
    void drawWhiteNote (int, juce::Graphics&, juce::Rectangle<float>, bool down, bool over, juce::Colour, juce::Colour) override;
    void drawBlackNote (int, juce::Graphics&, juce::Rectangle<float>, bool down, bool over, juce::Colour) override;
private:
    const Fonts& fonts;
};
}

class SynthoriumEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SynthoriumEditor (SynthoriumProcessor&);
    ~SynthoriumEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void step();                                                    // looks at the engine and moves the picture on (the timer does this, and the tests)
    static constexpr int baseW = 1100, baseH = 768;

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    void timerCallback() override { step(); }
    float get (const char* id) const { return processor.apvts.getRawParameterValue (id)->load(); }
    void paintBack (juce::Graphics&);
    void paintAnalog (juce::Graphics&);
    void paintStars (juce::Graphics&);
    void showSynth (int);
    juce::Rectangle<float> panelAt (int) const; int panelCount() const { return synth == meridian ? 8 : 6; }
    void place();
    void paintCard (juce::Graphics&, juce::Rectangle<float>, int slot);
    struct Back final : juce::Component { SynthoriumEditor* owner = nullptr; void paint (juce::Graphics& g) override { owner->paintBack (g); } };

    SynthoriumProcessor& processor;
    synthorium::Fonts fonts;                // before everything that draws with them
    synthorium::Look look { fonts };
    juce::Component content; Back back; juce::Path emblem;
    std::unique_ptr<ufx::PresetBar> presets;
    synthorium::Dome dome; synthorium::Vista vista;
    juce::OwnedArray<synthorium::Knob> knobs;
    juce::OwnedArray<synthorium::Knob> dials;                       // the analog synths' knobs; the last four of knobs serve all of them
    enum Box { range, subShape, widthFrom, waveShape, bass, loudness, keysHow, arp, arpSpeed, ensemble, range2, wave2, sync, slope, span, boxCount };
    juce::ComboBox boards[2], mode, octave, chooser, boxes[boxCount]; std::unique_ptr<CA> keysLink; int synth = -1;
    synthorium::Keys keys;
    std::vector<std::unique_ptr<SA>> attachments; std::vector<std::unique_ptr<CA>> boxAttachments;
    int shown[3] { -1, -1, -1 };
    juce::TooltipWindow tips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthoriumEditor)
};
