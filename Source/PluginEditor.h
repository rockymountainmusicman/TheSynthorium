#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "UserPresets.h"
#include "SongView.h"
#include "SpaceBar.h"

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

// Transpose, beside the keys: down, the number of semitones, up. The number itself goes back to 0 with a double click
class Shifter final : public juce::Slider
{
public:
    explicit Shifter (const Fonts&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseUp (const juce::MouseEvent&) override { pressed = 0; repaint(); }
    void mouseMove (const juce::MouseEvent& e) override { over = side (e.position); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { over = 0; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (side (e.position) == 0) turnTo (0); }
    juce::Rectangle<float> button (int which) const { return { which < 0 ? 9.0f : (float) getWidth() - 40, (float) getHeight() - 42, 31, 31 }; }
private:
    int side (juce::Point<float> p) const { return button (-1).contains (p) ? -1 : button (1).contains (p) ? 1 : 0; }
    void turnTo (double v) { ScopedDragNotification change (*this); setValue (v, juce::sendNotificationSync); }
    const Fonts& fonts; int over = 0, pressed = 0;
};

// a drawbar, as on a theatre organ: pull it down for more
class Drawbar final : public juce::Slider
{
public:
    Drawbar (const juce::String& label, const juce::String& help, juce::Colour, const Fonts&);
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent& e) override { over = true;  repaint(); juce::Slider::mouseEnter (e); }
    void mouseExit (const juce::MouseEvent& e) override  { over = false; repaint(); juce::Slider::mouseExit (e); }
private:
    const juce::String label; const juce::Colour colour; const Fonts& fonts; bool over = false;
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
    Vista (const Analog& a, const Duo& d) : analog (a), duo (d) {}
    void paint (juce::Graphics&) override;
    void show (int synth);
    void move();
private:
    struct Lit { float hz, cutoff, level; }; const Analog& analog; const Duo& duo; std::array<Lit, (size_t) Analog::cards> lit {}; juce::Image still; float stillScale = 0; bool dark = true, polar = false, city = false, shore = false, mill = false;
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

class SynthoriumEditor final : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit SynthoriumEditor (SynthoriumProcessor&);
    ~SynthoriumEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void step();                                                    // looks at the engine and moves the picture on (the timer does this, and the tests)
    void showSong (bool shown, bool tall = false);                  // the paper with the notes, in front of the synth
    synthorium::SongView& getSongView() { return paper; }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() == 1 && synthorium::SongView::opens (f[0]) && ! juce::File (f[0]).isAChildOf (synthorium::SongView::carried()); }
    void filesDropped (const juce::StringArray& f, int, int) override { if (isInterestedInFileDrag (f)) { showSong (true, paperTall); paper.openFile (juce::File (f[0])); } }
    bool keyPressed (const juce::KeyPress&) override;
    void parentHierarchyChanged() override;
    SpaceBar& getSpaceForTests() { return space; }
    static constexpr int baseW = 1100, baseH = 768;

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    void timerCallback() override { step(); }
    float get (const char* id) const { return processor.apvts.getRawParameterValue (id)->load(); }
    void paintBack (juce::Graphics&);
    void paintAnalog (juce::Graphics&);
    void paintStars (juce::Graphics&);
    void paintBars (juce::Graphics&);
    void showSynth (int);
    bool big() const { return synth == meridian || synth == vulcan; } juce::Rectangle<float> panelAt (int) const; int panelCount() const { return big() ? 8 : 6; }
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
    juce::OwnedArray<synthorium::Drawbar> bars;                     // the Solstice: two halves, then the whole, then the way out
    enum Box { range, subShape, widthFrom, waveShape, bass, loudness, keysHow, arp, arpSpeed, ensemble, range2, wave2, sync, slope, span, feet1, feet2, shape, boxCount };
    juce::ComboBox boards[2], mode, octave, chooser, boxes[boxCount]; std::unique_ptr<CA> keysLink; int synth = -1;
    synthorium::Keys keys; synthorium::Shifter shifter { fonts };
    juce::TextButton player { "Play" }, recorder { "Record" }, midiPage { "MIDI" }; synthorium::SongView paper { processor, fonts }; bool paperTall = false;
    std::vector<std::unique_ptr<SA>> attachments; std::vector<std::unique_ptr<CA>> boxAttachments;
    int shown[3] { -1, -1, -1 };
    SpaceBar space;
    juce::TooltipWindow tips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthoriumEditor)
};
