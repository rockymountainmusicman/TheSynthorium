#include "PluginEditor.h"
#include "Fonts.h"
#include "Emblem.h"

namespace synthorium
{
namespace
{
    using P = juce::Point<float>; using RF = juce::Rectangle<float>;
    const juce::Colour ink (0xff0e1726), night (0xff16263d), dusk (0xff27486a), plaster (0xffefe4c9), stone (0xffd3c29a), brass (0xffc99a45), brassDark (0xff7f5a22), lamp (0xffffe3a1), brick (0xff8c3b2a), rose (0xfff0a77c);
    constexpr float sweep = 2.35f, twoPi = juce::MathConstants<float>::twoPi;
    P turned (P c, float angle, float r) { return { c.x + std::sin (angle) * r, c.y - std::cos (angle) * r }; }

    void star (juce::Graphics& g, P c, float r)                     // four points, as on an old star chart
    {
        juce::Path p; for (int i = 0; i < 8; ++i) { const auto q = turned (c, (float) i * twoPi / 8, i % 2 ? r * 0.26f : r); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } p.closeSubPath(); g.fillPath (p);
    }
    juce::Path stepped (RF r, float s)                              // a panel with stepped corners, as over a theatre door
    {
        juce::Path p; p.startNewSubPath (r.getX() + 2 * s, r.getY()); p.lineTo (r.getRight() - 2 * s, r.getY()); p.lineTo (r.getRight() - 2 * s, r.getY() + s); p.lineTo (r.getRight() - s, r.getY() + s); p.lineTo (r.getRight() - s, r.getY() + 2 * s); p.lineTo (r.getRight(), r.getY() + 2 * s);
        p.lineTo (r.getRight(), r.getBottom() - 2 * s); p.lineTo (r.getRight() - s, r.getBottom() - 2 * s); p.lineTo (r.getRight() - s, r.getBottom() - s); p.lineTo (r.getRight() - 2 * s, r.getBottom() - s); p.lineTo (r.getRight() - 2 * s, r.getBottom()); p.lineTo (r.getX() + 2 * s, r.getBottom()); p.lineTo (r.getX() + 2 * s, r.getBottom() - s); p.lineTo (r.getX() + s, r.getBottom() - s); p.lineTo (r.getX() + s, r.getBottom() - 2 * s); p.lineTo (r.getX(), r.getBottom() - 2 * s);
        p.lineTo (r.getX(), r.getY() + 2 * s); p.lineTo (r.getX() + s, r.getY() + 2 * s); p.lineTo (r.getX() + s, r.getY() + s); p.lineTo (r.getX() + 2 * s, r.getY() + s); p.closeSubPath(); return p;
    }
    void panel (juce::Graphics& g, RF r, juce::Colour fill, juce::Colour line)
    {
        g.setColour (ink); g.fillPath (stepped (r.translated (2, 4), 6)); const auto p = stepped (r, 6); g.setGradientFill ({ fill.brighter (0.06f), 0, r.getY(), fill.darker (0.10f), 0, r.getBottom(), false }); g.fillPath (p);
        g.setColour (ink); g.strokePath (p, juce::PathStrokeType (2)); g.setColour (line); g.strokePath (stepped (r.reduced (5), 6), juce::PathStrokeType (1.2f));
    }
}

Fonts::Fonts() { using namespace fontdata; title = juce::Typeface::createSystemTypefaceFor (federo, sizeof federo); label = juce::Typeface::createSystemTypefaceFor (josefin, sizeof josefin); }

Look::Look (const Fonts& f) : fonts (f)
{
    setDefaultSansSerifTypeface (f.label);
    using C = juce::ComboBox; using B = juce::TextButton; using M = juce::PopupMenu; using T = juce::TooltipWindow; using A = juce::AlertWindow; using E = juce::TextEditor;
    setColour (C::backgroundColourId, plaster); setColour (C::textColourId, ink); setColour (C::outlineColourId, ink); setColour (C::arrowColourId, brassDark);
    setColour (B::buttonColourId, plaster); setColour (B::textColourOffId, ink); setColour (B::textColourOnId, ink);
    setColour (M::backgroundColourId, plaster); setColour (M::textColourId, ink); setColour (M::headerTextColourId, brick);
    setColour (M::highlightedBackgroundColourId, night); setColour (M::highlightedTextColourId, lamp);
    setColour (T::backgroundColourId, ink); setColour (T::textColourId, plaster); setColour (T::outlineColourId, brass);
    setColour (A::backgroundColourId, plaster); setColour (A::textColourId, ink); setColour (A::outlineColourId, ink);
    setColour (E::backgroundColourId, juce::Colours::white); setColour (E::textColourId, ink); setColour (E::outlineColourId, ink); setColour (juce::CaretComponent::caretColourId, ink);
}
void Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    const RF r (1, 1, (float) w - 2, (float) h - 2); g.setColour (b.findColour (juce::ComboBox::backgroundColourId)); g.fillRect (r); g.setColour (b.hasKeyboardFocus (true) ? brick : ink); g.drawRect (r, 1.6f);
    juce::Path p; const float x = (float) w - 16, y = (float) h * 0.5f; p.addTriangle (x - 5, y - 3, x + 5, y - 3, x, y + 4); g.setColour (brassDark); g.fillPath (p);
}
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& c, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1); g.setColour (down ? brass : over ? lamp : c.withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.45f)); g.fillRect (r); g.setColour (ink); g.drawRect (r, 1.6f);
}

// ---------------------------------------------------------------- knobs: brass setting circles, as on a telescope
Knob::Knob (const juce::String& name, const juce::String& help, float diameter, const Fonts& f) : d (diameter), fonts (f)
{
    setSliderStyle (RotaryHorizontalVerticalDrag); setTextBoxStyle (NoTextBox, false, 0, 0); setMouseDragSensitivity (220);
    setName (name); setTitle (name); setTooltip (help); setWantsKeyboardFocus (true);
}
void Knob::placeAt (float cx, float cy) { const float w = std::max (d + 28.0f, 98.0f); setBounds (RF (cx - w * 0.5f, cy - d * 0.5f - 9.0f, w, d + 50.0f).toNearestInt()); }
bool Knob::hitTest (int x, int y) { return centre().getDistanceFrom ({ (float) x, (float) y }) <= d * 0.5f + 6.0f; }
void Knob::paint (juce::Graphics& g)
{
    const auto c = centre(); const float r = d * 0.5f, angle = ((float) valueToProportionOfLength (getValue()) * 2 - 1) * sweep; auto disc = [&] (float q) { g.fillEllipse (c.x - q, c.y - q, 2 * q, 2 * q); };
    for (int i = 0; i <= 20; ++i) { const float a = ((float) i / 10 - 1) * sweep; g.setColour (a <= angle + 0.01f ? lamp : plaster.withAlpha (0.38f)); g.drawLine ({ turned (c, a, r + 3), turned (c, a, r + (i % 5 == 0 ? 8.0f : 5.5f)) }, i % 5 == 0 ? 1.8f : 1.1f); }
    g.setColour (ink); g.fillEllipse (c.x - r + 1, c.y - r + 3, 2 * r, 2 * r);
    g.setGradientFill ({ lamp, c.x - r * 0.6f, c.y - r, brassDark, c.x + r * 0.5f, c.y + r, false }); disc (r); g.setColour (ink); g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 1.4f);
    for (int i = 0; i < 36; ++i) { const float a = angle + (float) i * twoPi / 36; g.setColour (ink.withAlpha (0.55f)); g.drawLine ({ turned (c, a, r * 0.86f), turned (c, a, r * 0.97f) }, 1.0f); }
    g.setColour (ink); disc (r * 0.80f); g.setGradientFill ({ brass, c.x, c.y - r * 0.7f, brassDark, c.x, c.y + r * 0.7f, false }); disc (r * 0.74f);
    g.setColour (night); disc (r * 0.66f); g.setColour (over || hasKeyboardFocus (false) ? lamp : plaster);
    juce::Path hand; hand.addTriangle (turned (c, angle - 0.5f * juce::MathConstants<float>::pi, r * 0.10f), turned (c, angle + 0.5f * juce::MathConstants<float>::pi, r * 0.10f), turned (c, angle, r * 0.62f)); g.fillPath (hand); star (g, c, r * 0.30f); g.setColour (lamp); { const auto tip = turned (c, angle, r * 0.88f); g.setColour (brick); g.fillEllipse (tip.x - r * 0.07f, tip.y - r * 0.07f, r * 0.14f, r * 0.14f); }
    auto words = getLocalBounds().toFloat().withTop (c.y + r + 6);
    g.setColour (plaster); g.setFont (Fonts::of (fonts.label, 15.5f)); g.drawText (getName(), words.removeFromTop (16), juce::Justification::centred, false);
    g.setColour (over ? lamp : plaster.withAlpha (0.78f)); g.setFont (Fonts::of (fonts.label, 14.0f)); g.drawText (getTextFromValue (getValue()), words.removeFromTop (15), juce::Justification::centred, false);
}

// ---------------------------------------------------------------- the dome
Dome::Dome (const Sky& s) : sky (s) { lit.resize (sky.stars.size()); setTooltip ("Every star is one oscillator that is sounding: low on the left, high on the right, higher up when louder. The lines join one note's stars"); }
juce::Point<float> Dome::place (float hz, float level) const
{
    const float x = juce::jlimit (0.0f, 1.0f, std::log2 (std::max (30.0f, hz) / 30.0f) / 9.2f), a = (x - 0.5f) * 2.75f, up = 0.34f + 0.60f * std::pow (juce::jlimit (0.0f, 1.0f, level), 0.30f), rx = (float) getWidth() * 0.5f - 22, ry = (float) getHeight() - 52;
    return { (float) getWidth() * 0.5f + std::sin (a) * rx * up, (float) getHeight() - 34 - std::cos (a) * ry * up };
}
void Dome::move()
{
    bool any = false; for (size_t i = 0; i < lit.size(); ++i) { const float v = sky.stars[i].level.load (std::memory_order_relaxed), was = lit[i].level; lit[i] = { sky.stars[i].hz.load (std::memory_order_relaxed), v > was ? v : was * 0.72f }; if (lit[i].level < 0.0008f) lit[i].level = 0; any |= lit[i].level > 0; }
    if (any || ! dark) repaint();
    dark = ! any;
}
void Dome::paintStill (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(), cx = w * 0.5f, base = h - 26; juce::Path shell; shell.startNewSubPath (6, base); shell.addCentredArc (cx, base, cx - 6, base - 8, 0, -twoPi / 4, twoPi / 4, false); shell.closeSubPath();
    g.setColour (ink); g.fillPath (shell, juce::AffineTransform::translation (2, 4)); g.setGradientFill ({ juce::Colour (0xff0b1424), cx, 0, juce::Colour (0xff2c5a78), cx, base, false }); g.fillPath (shell);
    {
        juce::Graphics::ScopedSaveState save (g); g.reduceClipRegion (shell);
        for (int i = 0; i < 4; ++i) { const float q = 0.38f + 0.19f * (float) i; g.setColour (plaster.withAlpha (0.07f)); juce::Path ring; ring.addCentredArc (cx, base, (cx - 6) * q, (base - 8) * q, 0, -twoPi / 4, twoPi / 4, true); g.strokePath (ring, juce::PathStrokeType (1)); }
        for (int i = 1; i < 12; ++i) { const float a = ((float) i / 6 - 1) * twoPi / 4; g.drawLine (cx + std::sin (a) * 50, base - std::cos (a) * 40, cx + std::sin (a) * cx, base - std::cos (a) * base, 1.0f); }
        juce::Random q (1930); for (int i = 0; i < 170; ++i) { const float r = 0.5f + 0.9f * q.nextFloat() * q.nextFloat(); g.setColour (plaster.withAlpha (0.15f + 0.4f * q.nextFloat())); g.fillEllipse (q.nextFloat() * w, q.nextFloat() * base * 0.92f, 2 * r, 2 * r); }
        // the city at the foot of the sky
        g.setColour (juce::Colour (0xff0d1a2b)); juce::Random c (7); float x = 0; while (x < w) { const float bw = 12 + c.nextFloat() * 22, mid = 1 - std::abs (x / w - 0.5f) * 1.2f, bh = 14 + c.nextFloat() * 30 * mid; g.fillRect (x, base - bh, bw, bh); if (c.nextFloat() < 0.4f) { g.fillRect (x + bw * 0.25f, base - bh - 6, bw * 0.5f, 6.0f); g.fillRect (x + bw * 0.45f, base - bh - 16, 1.6f, 12.0f); } x += bw + 1; }
        juce::Random lights (11); g.setColour (lamp.withAlpha (0.65f)); for (int i = 0; i < 70; ++i) g.fillRect (std::floor (lights.nextFloat() * w), base - 4 - std::floor (lights.nextFloat() * 4) * 4, 1.6f, 2.0f);
        // the star projector: two globes on a lattice
        auto globe = [&] (float gx, float gy, float r) { g.setColour (ink); g.fillEllipse (gx - r - 2, gy - r - 2, 2 * r + 4, 2 * r + 4); g.setGradientFill ({ lamp, gx - r * 0.5f, gy - r, brassDark, gx + r * 0.5f, gy + r, false }); g.fillEllipse (gx - r, gy - r, 2 * r, 2 * r); g.setColour (ink); for (int i = 0; i < 9; ++i) { const auto p2 = turned ({ gx, gy }, (float) i * 0.7f, r * (i % 2 ? 0.72f : 0.36f)); g.fillEllipse (p2.x - 1.7f, p2.y - 1.7f, 3.4f, 3.4f); } };
        g.setColour (ink); for (float s : { -1.0f, 1.0f }) { g.drawLine (cx + s * 8, base - 40, cx + s * 30, base, 5); } g.setColour (brass); for (float s : { -1.0f, 1.0f }) g.drawLine (cx + s * 8, base - 40, cx + s * 30, base, 2);
        g.setColour (ink); g.drawLine (cx - 30, base - 30, cx + 30, base - 60, 13); g.setColour (brass); g.drawLine (cx - 30, base - 30, cx + 30, base - 60, 8); g.setColour (ink); for (int i = 0; i < 5; ++i) g.drawLine (cx - 18 + (float) i * 8, base - 31 - (float) i * 4, cx - 14 + (float) i * 8, base - 42 - (float) i * 4, 1.4f); globe (cx - 34, base - 28, 14); globe (cx + 34, base - 62, 14);
    }
    g.setColour (brass); g.strokePath (shell, juce::PathStrokeType (5)); g.setColour (ink); g.strokePath (shell, juce::PathStrokeType (1)); g.setColour (lamp.withAlpha (0.8f)); { juce::Path in; in.addCentredArc (cx, base, cx - 13, base - 15, 0, -twoPi / 4, twoPi / 4, true); g.strokePath (in, juce::PathStrokeType (1)); }
}
void Dome::paint (juce::Graphics& g)
{
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    if (still.isNull() || ! juce::approximatelyEqual (scale, stillScale)) { stillScale = scale; still = juce::Image (juce::Image::ARGB, juce::roundToInt ((float) getWidth() * scale), juce::roundToInt ((float) getHeight() * scale), true); juce::Graphics q (still); q.addTransform (juce::AffineTransform::scale (scale)); paintStill (q); }
    g.drawImageTransformed (still, juce::AffineTransform::scale (1 / scale));
    std::array<std::pair<float, P>, maxOscs> chain;
    for (size_t base = 0; base < lit.size(); base += maxOscs)
    {
        const bool second = (base / maxOscs) % 2 == 1; int n = 0;
        for (size_t i = base; i < base + maxOscs; ++i) if (lit[i].level > 0) chain[(size_t) n++] = { lit[i].hz, place (lit[i].hz, lit[i].level) };
        std::sort (chain.begin(), chain.begin() + n, [] (auto& a, auto& b) { return a.first < b.first; }); const auto colour = second ? rose : lamp;
        g.setColour (colour.withAlpha (0.34f)); for (int i = 1; i < n; ++i) g.drawLine ({ chain[(size_t) i - 1].second, chain[(size_t) i].second }, 1.1f);
        for (size_t i = base; i < base + maxOscs; ++i) if (const float v = lit[i].level; v > 0) { const auto at = place (lit[i].hz, v); const float r = 3.0f + 8.5f * std::pow (std::min (1.0f, v), 0.4f); g.setColour (colour.withAlpha (0.16f)); g.fillEllipse (at.x - r, at.y - r, 2 * r, 2 * r); g.setColour (colour); star (g, at, r); }
    }
}

// ---------------------------------------------------------------- the keys
Keys::Keys (juce::MidiKeyboardState& s, const Fonts& f) : juce::MidiKeyboardComponent (s, horizontalKeyboard), fonts (f)
{
    setAvailableRange (28, 88); setScrollButtonsVisible (false); setLowestVisibleKey (28); setBlackNoteLengthProportion (0.62f); setKeyPressBaseOctave (4); setTitle ("Keyboard");
    setColour (whiteNoteColourId, plaster); setColour (keySeparatorLineColourId, ink);
}
void Keys::drawWhiteNote (int note, juce::Graphics& g, RF r, bool down, bool over, juce::Colour, juce::Colour)
{
    g.setColour (down ? lamp : over ? plaster.brighter (0.4f) : plaster); g.fillRect (r); g.setColour (down ? brass : stone); g.fillRect (r.withTop (r.getBottom() - 6)); g.setColour (ink); g.fillRect (r.getX(), r.getY(), 1.4f, r.getHeight()); if (note == 88) g.fillRect (r.getRight() - 1.4f, r.getY(), 1.4f, r.getHeight());
    if (down) { g.setColour (brick); star (g, { r.getCentreX() + 0.7f, r.getBottom() - 34 }, 7); }
    if (note % 12 == 0) { g.setColour (ink.withAlpha (0.7f)); g.setFont (Fonts::of (fonts.label, 13)); g.drawText ("C" + juce::String (note / 12 - 1), r.withTop (r.getBottom() - 24).withHeight (16), juce::Justification::centred, false); }
}
void Keys::drawBlackNote (int, juce::Graphics& g, RF r, bool down, bool over, juce::Colour)
{
    g.setColour (ink); g.fillRect (r); g.setColour (down ? brass : dusk.darker (over ? 0.2f : 0.55f)); g.fillRect (r.reduced (3).withTrimmedBottom (5));
}
}

// ---------------------------------------------------------------- the window
using namespace synthorium;

SynthoriumEditor::SynthoriumEditor (SynthoriumProcessor& p) : AudioProcessorEditor (&p), processor (p), dome (p.getSky()), keys (p.keys, fonts)
{
    setLookAndFeel (&look); emblem = juce::Drawable::parseSVGPath (emblemPath);
    addAndMakeVisible (content);
    back.owner = this; back.setInterceptsMouseClicks (false, false); back.setBufferedToImage (true); content.addAndMakeVisible (back);
    juce::StringArray factory; for (int i = 0; i < processor.getNumPresets(); ++i) factory.add (processor.getPresetName (i));
    presets = std::make_unique<ufx::PresetBar> (processor, "The Synthorium", factory, [this] (int i) { processor.applyPreset (i); }); content.addAndMakeVisible (*presets);
    content.addAndMakeVisible (dome); content.addAndMakeVisible (keys); keys.setTooltip ("Play with the mouse: lower on a key is harder. Or use a MIDI keyboard");

    auto& st = processor.apvts;
    for (int s = 0; s < 2; ++s)
    {
        auto& b = boards[s]; juce::String family; int n = 0; for (const auto& v : voices()) { if (family != v.family) { family = v.family; b.addSectionHeading (family); } b.addItem (v.name, ++n); }
        b.setTitle (s == 0 ? "First voice" : "Second voice"); b.setTooltip (s == 0 ? "The first voice. Choosing one also sets Vibrato, Chorus and Room the way it is usually heard" : "The second voice. Set Voices to Together or Split to hear it");
        b.onChange = [this, s] { if (const int i = boards[s].getSelectedId() - 1; i >= 0 && i != (int) get (s == 0 ? "first" : "second")) processor.chooseVoice (s, i); }; content.addAndMakeVisible (b);
    }
    auto list = [&] (juce::ComboBox& b, const char* id, const char* title, const char* help) { b.addItemList (dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (id))->choices, 1); b.setTitle (title); b.setTooltip (help); content.addAndMakeVisible (b); boxAttachments.push_back (std::make_unique<CA> (st, id, b)); };
    list (mode, "mode", "Voices", "First Only, both Together on every key, or Split: the first voice below the Split key and the second from there up");
    list (octave, "octave", "Second octave", "Moves the second voice up or down");

    auto percent = [] (double v) { return juce::String (juce::roundToInt (v)) + "%"; }; auto time = [] (double v) { return v >= 1000 ? juce::String (v / 1000, 1) + " s" : juce::String (juce::roundToInt (v)) + " ms"; }; auto times = [] (double v) { return "x " + juce::String (v / 100, 2); };
    auto dB = [] (double v) { return (v > 0.04 ? "+" : "") + juce::String (std::abs (v) < 0.05 ? 0.0 : v, 1) + " dB"; };
    auto knob = [&] (const char* id, const char* name, const char* help, float d, std::function<juce::String (double)> text)
    {
        auto* k = knobs.add (new Knob (name, help, d, fonts)); content.addAndMakeVisible (k); attachments.push_back (std::make_unique<SA> (st, id, *k));
        k->textFromValueFunction = std::move (text); k->updateText(); k->setDoubleClickReturnValue (true, st.getParameter (id)->convertFrom0to1 (st.getParameter (id)->getDefaultValue()));
    };
    knob ("timbre", "Timbre", "Every voice is written twice, for a soft and for a hard touch. This sets where between the two you are", 64, percent);
    knob ("timbretouch", "Timbre Touch", "How much playing harder moves the timbre", 46, percent);
    knob ("loudtouch", "Loud Touch", "How much playing harder makes it louder", 46, percent);
    knob ("metal", "Metal", "How far the oscillators bend one another: 0 leaves plain sine waves, more gives brass, bells and bite", 46, percent);
    knob ("bright", "Bright", "The high partials: fewer to the left, more to the right", 46, dB);
    knob ("life", "Life", "Lets every oscillator drift by itself, so that no two notes are quite the same", 46, percent);
    knob ("attack", "Attack", "Makes every note come in more slowly", 46, time);
    knob ("decay", "Decay", "Makes everything that happens in a note shorter or longer", 46, times);
    knob ("release", "Release", "How slowly a note goes after you let go", 46, times);
    knob ("glide", "Glide", "Slides from the last note to the next", 46, time);
    knob ("mix", "Mix", "From the first voice to the second, when they play Together", 46, percent);
    knob ("detune", "Detune", "Tunes the second voice away from the first, so that they beat", 46, [] (double v) { return (v > 0 ? "+" : "") + juce::String (v, std::abs (v - std::round (v)) > 0.01 ? 1 : 0) + " cents"; });
    knob ("split", "Split Key", "Where the second voice begins when Voices is on Split", 46, [] (double v) { return juce::MidiMessage::getMidiNoteName (juce::roundToInt (v), true, true, 4); });
    knob ("vibspeed", "Vibrato", "How fast the vibrato is", 46, [] (double v) { return juce::String (v, 1) + " Hz"; });
    knob ("vibdepth", "Depth", "How deep the vibrato is. The mod wheel adds more", 46, [] (double v) { return juce::String (v, v < 10 ? 1 : 0) + " cents"; });
    knob ("vibdelay", "Delay", "How long a note waits before its vibrato starts", 46, [] (double v) { return juce::String (v, 2) + " s"; });
    knob ("warmth", "Warmth", "The amplifier it leaves through: from clean to round and rich", 46, percent);
    knob ("chorus", "Chorus", "Two slow copies, one on each side", 46, percent);
    knob ("room", "Room", "The hall under the dome", 46, percent);
    knob ("level", "Level", "How loud it all is", 46, dB);

    setResizable (true, true); setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 2, baseH * 2); getConstrainer()->setFixedAspectRatio ((double) baseW / baseH);
    step(); setSize (baseW, baseH); startTimerHz (24);
}
SynthoriumEditor::~SynthoriumEditor() { stopTimer(); setLookAndFeel (nullptr); }

void SynthoriumEditor::step()
{
    const int now[3] { (int) get ("first"), (int) get ("second"), (int) get ("mode") };
    if (now[0] != shown[0] || now[1] != shown[1] || now[2] != shown[2])
    {
        for (int s = 0; s < 2; ++s) boards[s].setSelectedId (now[s] + 1, juce::dontSendNotification);
        for (int s = 0; s < 3; ++s) shown[s] = now[s];
        for (auto* k : knobs) { const auto n = k->getName(); if (n == "Mix" || n == "Detune" || n == "Split Key") k->setAlpha ((n == "Mix" ? now[2] == together : n == "Detune" ? now[2] != oneVoice : now[2] == split) ? 1.0f : 0.42f); }
        octave.setAlpha (now[2] != oneVoice ? 1.0f : 0.42f); back.repaint();
    }
    dome.move();
}

void SynthoriumEditor::paint (juce::Graphics& g) { g.fillAll (night); }

void SynthoriumEditor::paintCard (juce::Graphics& g, RF r, int slot)
{
    const auto& v = voices()[(size_t) juce::jmax (0, shown[slot])]; const bool on = slot == 0 || shown[2] != oneVoice;
    panel (g, r, plaster, brassDark); g.setColour (ink); g.setFont (Fonts::of (fonts.title, 21)); g.drawText (slot == 0 ? "First voice" : "Second voice", r.reduced (20, 0).withY (r.getY() + 12).withHeight (26), juce::Justification::centredLeft, false);
    g.setColour (slot == 0 ? brass : brick); star (g, { r.getRight() - 30, r.getY() + 25 }, 11);

    // its star chart: the oscillators from low to high, as loud as they are. Rings are the ones that bend another
    const auto chart = RF (r.getX() + 20, r.getY() + 82, r.getWidth() - 40, 116); g.setColour (night); g.fillRect (chart); g.setColour (ink); g.drawRect (chart, 1.6f);
    g.setColour (plaster.withAlpha (0.10f)); for (int i = 1; i < 6; ++i) g.fillRect (chart.getX() + chart.getWidth() * (float) i / 6, chart.getY(), 1.0f, chart.getHeight()); for (int i = 1; i < 3; ++i) g.fillRect (chart.getX(), chart.getY() + chart.getHeight() * (float) i / 3, chart.getWidth(), 1.0f);
    std::vector<P> at; for (size_t i = 0; i < v.oscs.size(); ++i) { const auto& o = v.oscs[i]; const float loud = o.into >= 0 ? juce::jlimit (0.0f, 1.0f, o.hard / 5) : juce::jlimit (0.0f, 1.0f, 1 + std::log10 (std::max (0.01f, o.hard)) / 2); at.push_back ({ chart.getX() + 26 + (chart.getWidth() - 52) * juce::jlimit (0.0f, 1.0f, (std::log2 (o.ratio) + 1) / 5) + o.side * 12, chart.getBottom() - 16 - (chart.getHeight() - 34) * loud }); }
    const auto colour = slot == 0 ? lamp : rose; const float a = on ? 1.0f : 0.45f; std::vector<size_t> heard; for (size_t i = 0; i < at.size(); ++i) if (v.oscs[i].into < 0) heard.push_back (i); std::sort (heard.begin(), heard.end(), [&] (size_t x, size_t y) { return at[x].x < at[y].x; });
    g.setColour (colour.withAlpha (0.55f * a)); for (size_t i = 1; i < heard.size(); ++i) g.drawLine ({ at[heard[i - 1]], at[heard[i]] }, 1.2f);
    for (size_t i = 0; i < at.size(); ++i) if (v.oscs[i].into >= 0) { const float dash[] { 3, 3 }; g.setColour (plaster.withAlpha (0.5f * a)); g.drawDashedLine ({ at[i], at[(size_t) v.oscs[i].into] }, dash, 2, 1.0f); g.setColour (night); g.fillEllipse (at[i].x - 4, at[i].y - 4, 8, 8); g.setColour (plaster.withAlpha (a)); g.drawEllipse (at[i].x - 4, at[i].y - 4, 8, 8, 1.4f); }
    g.setColour (colour.withAlpha (a)); for (auto i : heard) star (g, at[i], 5 + 6 * (chart.getBottom() - at[i].y) / chart.getHeight());
    g.setFont (Fonts::of (fonts.label, 14.5f)); g.setColour (ink); g.drawFittedText (v.about, r.reduced (18, 0).withTop (chart.getBottom() + 7).withBottom (r.getBottom() - 11).toNearestInt(), juce::Justification::centred, 2, 1.0f);
}

void SynthoriumEditor::paintBack (juce::Graphics& g)
{
    g.setGradientFill ({ juce::Colour (0xff101c30), 0, 0, dusk.darker (0.35f), 0, (float) baseH, false }); g.fillAll();
    { g.setColour (brass.withAlpha (0.07f)); for (int i = 0; i < 25; ++i) { const float b = ((float) i / 12 - 1) * 1.5f; juce::Path ray; const P o (baseW * 0.5f, 330); ray.addTriangle (o, turned (o, b - 0.03f, 900), turned (o, b + 0.03f, 900)); g.fillPath (ray); } }      // a sunburst behind the dome
    // the frieze over the door
    g.setColour (plaster); g.fillRect (0, 0, baseW, 58); g.setColour (ink); g.fillRect (0, 58, baseW, 3); g.setColour (brass); g.fillRect (0, 61, baseW, 5); g.setColour (ink); g.fillRect (0, 66, baseW, 2);
    g.setFont (Fonts::of (fonts.title, 41)); g.setColour (brass.withAlpha (0.55f)); g.drawText ("The Synthorium", 24, 9, 400, 46, juce::Justification::centredLeft, false); g.setColour (ink); g.drawText ("The Synthorium", 22, 7, 400, 46, juce::Justification::centredLeft, false);
    for (int i = 0; i < 3; ++i) { g.setColour (i == 1 ? brick : brass); star (g, { 336.0f + (float) i * 22, 30.0f }, i == 1 ? 11.0f : 7.0f); }

    paintCard (g, { 14, 80, 300, 262 }, 0); paintCard (g, { (float) baseW - 314, 80, 300, 262 }, 1);
    // the steps under the dome, with the instrument's name
    for (int i = 0; i < 3; ++i) { const float q = (float) (2 - i) * 9; const RF s (332 + q, 321 + (float) i * 9, (float) baseW - 664 - 2 * q, 10); g.setColour (i == 1 ? plaster : stone); g.fillRect (s); g.setColour (ink); g.drawRect (s, 1.2f); }
    const RF plate (baseW * 0.5f - 112, 321, 224, 26); g.setColour (ink); g.fillRect (plate.translated (1, 3)); g.setGradientFill ({ lamp, 0, plate.getY(), brass, 0, plate.getBottom(), false }); g.fillRect (plate); g.setColour (ink); g.drawRect (plate, 1.6f); g.drawRect (plate.reduced (4), 0.8f); g.setFont (Fonts::of (fonts.title, 20)); g.drawText ("Constellation '82", plate.translated (0, 1), juce::Justification::centred, false);

    panel (g, { 14, 354, (float) baseW - 28, 130 }, brick.darker (0.25f), lamp.withAlpha (0.5f)); panel (g, { 14, 494, 650, 130 }, juce::Colour (0xff1d3a4f), lamp.withAlpha (0.4f)); panel (g, { 674, 494, (float) baseW - 688, 130 }, juce::Colour (0xff1d3a4f), lamp.withAlpha (0.4f));
    g.setColour (plaster); g.setFont (Fonts::of (fonts.label, 14.5f)); auto tag = [&] (const char* t, const juce::Component& c) { g.drawText (t, RF ((float) c.getX(), (float) c.getY() - 17, 130, 16), juce::Justification::centredLeft, false); }; tag ("Voices", mode); tag ("Second Octave", octave);

    const auto k = keys.getBounds().toFloat(); g.setColour (ink); g.fillRect (k.expanded (8, 7)); g.setColour (brass); g.drawRect (k.expanded (8, 7), 1.4f); g.setColour (brick); g.fillRect (k.getX(), k.getY() - 4, k.getWidth(), 4.0f);
    g.setColour (plaster); g.fillPath (emblem, emblem.getTransformToScaleToFit ({ 1022, 646, 44, 44 }, true)); g.setFont (Fonts::of (fonts.title, 17)); g.drawText ("Umberfield", 994, 694, 100, 20, juce::Justification::centred, false); g.setFont (Fonts::of (fonts.label, 13)); g.drawText ("Audio", 994, 713, 100, 16, juce::Justification::centred, false);
}

void SynthoriumEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW)); content.setBounds (0, 0, baseW, baseH);
    presets->setBounds (560, 15, baseW - 580, 29); dome.setBounds (330, 72, baseW - 660, 272);
    boards[0].setBounds (34, 122, 260, 29); boards[1].setBounds (baseW - 294, 122, 260, 29);
    const float top[10] { 76, 192, 296, 398, 500, 602, 704, 806, 908, 1012 }; for (int i = 0; i < 10; ++i) knobs[i]->placeAt (top[i], i == 0 ? 401.0f : 402.0f);
    mode.setBounds (32, 526, 118, 26); octave.setBounds (32, 580, 118, 26);
    const float left[6] { 202, 284, 366, 448, 530, 610 }; for (int i = 0; i < 6; ++i) knobs[10 + i]->placeAt (left[i], 542);
    const float right[4] { 730, 828, 926, 1024 }; for (int i = 0; i < 4; ++i) knobs[16 + i]->placeAt (right[i], 542);
    keys.setBounds (24, 644, 954, 110); keys.setKeyWidth (954.0f / 36.0f);
    back.setBounds (content.getLocalBounds()); back.repaint();
}
