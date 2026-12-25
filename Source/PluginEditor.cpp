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
Knob::Knob (const juce::String& name, const juce::String& help, float diameter, const Fonts& f) : tone { brass, brassDark, night }, d (diameter), fonts (f)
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
    g.setGradientFill ({ tone.light.brighter (0.35f), c.x - r * 0.6f, c.y - r, tone.dark, c.x + r * 0.5f, c.y + r, false }); disc (r); g.setColour (ink); g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 1.4f);
    for (int i = 0; i < 36; ++i) { const float a = angle + (float) i * twoPi / 36; g.setColour (ink.withAlpha (0.55f)); g.drawLine ({ turned (c, a, r * 0.86f), turned (c, a, r * 0.97f) }, 1.0f); }
    g.setColour (ink); disc (r * 0.80f); g.setGradientFill ({ tone.light, c.x, c.y - r * 0.7f, tone.dark, c.x, c.y + r * 0.7f, false }); disc (r * 0.74f);
    g.setColour (tone.face); disc (r * 0.66f); g.setColour (over || hasKeyboardFocus (false) ? lamp : plaster);
    juce::Path hand; hand.addTriangle (turned (c, angle - 0.5f * juce::MathConstants<float>::pi, r * 0.10f), turned (c, angle + 0.5f * juce::MathConstants<float>::pi, r * 0.10f), turned (c, angle, r * 0.62f)); g.fillPath (hand); star (g, c, r * 0.30f); g.setColour (lamp); { const auto tip = turned (c, angle, r * 0.88f); g.setColour (brick); g.fillEllipse (tip.x - r * 0.07f, tip.y - r * 0.07f, r * 0.14f, r * 0.14f); }
    auto words = getLocalBounds().toFloat().withTop (c.y + r + 6);
    g.setColour (plaster); g.setFont (Fonts::of (fonts.label, 15.5f)); g.drawText (getName(), words.removeFromTop (16), juce::Justification::centred, false);
    g.setColour (over ? lamp : plaster.withAlpha (0.78f)); g.setFont (Fonts::of (fonts.label, 14.0f)); g.drawText (getTextFromValue (getValue()), words.removeFromTop (15), juce::Justification::centred, false);
}

Drawbar::Drawbar (const juce::String& l, const juce::String& help, juce::Colour c, const Fonts& f) : label (l), colour (c), fonts (f)
{
    setSliderStyle (LinearBarVertical); setSliderStyle (LinearVertical); setTextBoxStyle (NoTextBox, false, 0, 0); setSliderSnapsToMousePosition (false); setMouseDragSensitivity (130); setTooltip (help); setWantsKeyboardFocus (true);
}
void Drawbar::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), cx = w * 0.5f, top = 3, travel = (float) getHeight() - 32 - 22, at = top + travel * (1 - (float) valueToProportionOfLength (getValue())); const bool lit = over || hasKeyboardFocus (false);
    g.setColour (ink); g.fillRect (cx - 3.5f, top, 7.0f, travel + 20); g.setColour (stone); for (int i = 0; i <= 4; ++i) { const float y = top + 10 + travel * (float) i / 4; g.fillRect (cx - 14, y, 8.0f, 1.0f); g.fillRect (cx + 6, y, 8.0f, 1.0f); }
    if (const auto r = getRange(); r.getStart() < 0) { const float y = top + 10 + travel * 0.5f; g.setColour (brick); g.fillRect (cx - 14, y - 0.5f, 28.0f, 2.0f); }
    const RF cap (cx - 12, at, 24, 20); g.setColour (ink.withAlpha (0.35f)); g.fillRoundedRectangle (cap.translated (1.5f, 3), 4); g.setGradientFill ({ colour.brighter (lit ? 0.5f : 0.25f), 0, cap.getY(), colour.darker (0.25f), 0, cap.getBottom(), false }); g.fillRoundedRectangle (cap, 4); g.setColour (ink); g.drawRoundedRectangle (cap, 4, 1.4f); g.setColour (plaster); g.fillRect (cap.getX() + 4, cap.getCentreY() - 1, 16.0f, 2.0f);
    auto words = getLocalBounds().toFloat().removeFromBottom (29); g.setColour (ink); g.setFont (Fonts::of (fonts.label, w < 42 ? 11.8f : 13.5f)); g.drawFittedText (label, words.removeFromTop (15).toNearestInt(), juce::Justification::centred, 1, 0.8f);
    g.setColour (lit ? brick : ink.withAlpha (0.72f)); g.setFont (Fonts::of (fonts.label, 11.5f)); g.drawText (getTextFromValue (getValue()), words.removeFromTop (13), juce::Justification::centred, false);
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

// ---------------------------------------------------------------- the window of the Comet and the Aurora
namespace { const juce::Colour rust (0xffc4452f), wine (0xff5a1a1c), steel (0xffd9dcd8), steelDark (0xff5d6468), iceLight (0xffbfe6dc), iceDark (0xff2f6a70), polarNight (0xff0a1c2e), glow (0xff7df0b4), violet (0xffb08cf0); }
void Vista::show (int synth)
{
    polar = synth == aurora; city = synth == meridian; shore = synth == solstice; mill = synth == vulcan; still = {}; setTooltip (mill ? "Every flame is one circuit of a note: low on the left, high on the right, taller when the filter opens" : polar ? "Every curtain of light is one note: low on the left, high on the right, taller when the filter opens" : shore ? "Every ray of the sun is one note: low on the left, high on the right, longer when the filter opens" : city ? "Every searchlight is one note: low on the left, high on the right, longer when the filter opens" : "The comet is the note that sounds: low on the left, high on the right, with a longer tail when the filter opens"); repaint();
}
void Vista::move()
{
    bool any = false; for (size_t i = 0; i < lit.size(); ++i) { const auto& s = shore ? duo.glow[i] : analog.glow[i]; const float v = s.level.load (std::memory_order_relaxed), was = lit[i].level; lit[i] = { s.hz.load (std::memory_order_relaxed), s.cutoff.load (std::memory_order_relaxed), v > was ? v : was * 0.7f }; if (lit[i].level < 0.002f) lit[i].level = 0; any |= lit[i].level > 0; }
    if (any || ! dark) repaint();
    dark = ! any;
}
void Vista::paintStill (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(); const RF all (0, 0, w, h); juce::Random q (polar ? 1884 : 1910);
    g.setGradientFill (polar ? juce::ColourGradient (polarNight, 0, 0, juce::Colour (0xff1f5a68), 0, h, false) : juce::ColourGradient (juce::Colour (0xff151428), 0, 0, juce::Colour (0xffb5533a), 0, h * 1.05f, false)); if (! polar) { juce::ColourGradient c (juce::Colour (0xff151428), 0, 0, juce::Colour (0xffe08a4c), 0, h, false); c.addColour (0.55, juce::Colour (0xff4b2140)); g.setGradientFill (c); } g.fillRect (all);
    for (int i = 0; i < 150; ++i) { const float r = 0.5f + 0.9f * q.nextFloat() * q.nextFloat(), y = q.nextFloat() * h * 0.62f; g.setColour (plaster.withAlpha (0.15f + 0.45f * q.nextFloat())); g.fillEllipse (q.nextFloat() * w, y, 2 * r, 2 * r); }
    if (shore)
    {   // the sun comes up behind the islands
        juce::ColourGradient c (juce::Colour (0xff274b66), 0, 0, juce::Colour (0xffffd48a), 0, h * 0.72f, false); c.addColour (0.45, juce::Colour (0xffd98a72)); g.setGradientFill (c); g.fillRect (all); const float sea = h - 26, cx = w * 0.5f; juce::Random d (1935);
        g.setColour (juce::Colour (0xfffff0c4).withAlpha (0.10f)); for (int i = -8; i <= 8; ++i) { juce::Path ray; const float a = (float) i * 0.18f; ray.addTriangle ({ cx, sea }, turned ({ cx, sea }, a - 0.035f, 700), turned ({ cx, sea }, a + 0.035f, 700)); g.fillPath (ray); }
        g.setColour (plaster.withAlpha (0.55f)); for (int i = 0; i < 6; ++i) { const float x = d.nextFloat() * w, y = 12 + d.nextFloat() * 24, l = 60 + d.nextFloat() * 110; g.fillRoundedRectangle (x, y, l, 3.0f, 1.5f); g.fillRoundedRectangle (x + l * 0.2f, y + 6, l * 0.9f, 2.4f, 1.2f); }
        g.setGradientFill ({ juce::Colour (0xfffff3cf), cx, sea - 34, juce::Colour (0xffe8743b), cx, sea, false }); g.fillEllipse (cx - 34, sea - 34, 68, 68);
        auto island = [&] (float x, float wide, float tall, juce::Colour k) { juce::Path p; p.startNewSubPath (x, sea); p.cubicTo (x + wide * 0.25f, sea - tall * 0.3f, x + wide * 0.35f, sea - tall, x + wide * 0.5f, sea - tall); p.cubicTo (x + wide * 0.68f, sea - tall, x + wide * 0.72f, sea - tall * 0.35f, x + wide, sea); p.closeSubPath(); g.setColour (k); g.fillPath (p); };
        island (90, 230, 30, juce::Colour (0xff8a5a62)); island (-60, 240, 44, juce::Colour (0xff3d4a5c)); island (w - 330, 210, 26, juce::Colour (0xff8a5a62)); island (w - 210, 280, 46, juce::Colour (0xff3d4a5c));
        juce::ColourGradient s (juce::Colour (0xffd9966a), 0, sea, juce::Colour (0xff1d4a5e), 0, h, false); g.setGradientFill (s); g.fillRect (0.0f, sea, w, h - sea); g.setColour (juce::Colour (0xffffe2a8).withAlpha (0.75f)); for (int i = 0; i < 34; ++i) { const float y = sea + 2 + d.nextFloat() * 20, l = 8 + d.nextFloat() * 30, off = (d.nextFloat() - 0.5f) * (60 + (y - sea) * 9); g.fillRect (cx + off - l / 2, y, l, 1.4f); }
        // a sailing yacht, and a flying boat on its way in
        const float bx = w * 0.27f, by = sea + 13; g.setColour (ink); { juce::Path b; b.startNewSubPath (bx - 24, by - 5); b.lineTo (bx + 26, by - 5); b.lineTo (bx + 17, by + 2); b.lineTo (bx - 18, by + 2); b.closeSubPath(); g.fillPath (b); g.fillRect (bx - 0.8f, by - 47, 1.8f, 43.0f); } g.setColour (plaster); { juce::Path a; a.addTriangle (bx - 3, by - 44, bx - 3, by - 9, bx - 21, by - 9); a.addTriangle (bx + 3, by - 42, bx + 3, by - 9, bx + 23, by - 9); g.fillPath (a); }
        const float fx = w * 0.77f, fy = 26; g.setColour (ink); { juce::Path f; f.startNewSubPath (fx - 40, fy - 4); f.lineTo (fx - 46, fy - 15); f.lineTo (fx - 38, fy - 15); f.lineTo (fx - 28, fy - 5); f.lineTo (fx + 24, fy - 6); f.quadraticTo (fx + 36, fy - 4, fx + 38, fy + 1); f.quadraticTo (fx + 20, fy + 9, fx - 4, fy + 6); f.closeSubPath(); g.fillPath (f); g.fillRoundedRectangle (fx - 14, fy - 12, 40, 4, 2); g.fillRect (fx + 2, fy - 9, 2.0f, 5.0f); g.fillEllipse (fx + 22, fy - 15, 5, 10); } g.setColour (lamp); for (int i = 0; i < 5; ++i) g.fillRect (fx - 16 + (float) i * 8, fy - 2, 3.5f, 2.6f);
        g.setColour (ink); g.drawRect (all, 3); g.setColour (plaster); g.drawRect (all.reduced (4), 1.6f); return;
    }
    if (mill)
    {   // a steelworks at night: chimneys, roofs like a saw, and the furnace at the end
        juce::ColourGradient c (juce::Colour (0xff0a0e16), 0, 0, juce::Colour (0xff8e3a1c), 0, h, false); c.addColour (0.55, juce::Colour (0xff232a3a)); g.setGradientFill (c); g.fillRect (all); juce::Random d (1930); const auto iron = juce::Colour (0xff0b0d12), wall = juce::Colour (0xff1b202b);
        for (int i = 0; i < 60; ++i) { g.setColour (plaster.withAlpha (0.10f + 0.35f * d.nextFloat())); g.fillEllipse (d.nextFloat() * w, d.nextFloat() * h * 0.45f, 1.3f, 1.3f); }
        { const P m (96, 32); g.setColour (juce::Colour (0xffd8662f).withAlpha (0.20f)); g.fillEllipse (m.x - 27, m.y - 27, 54, 54); g.setGradientFill ({ juce::Colour (0xfff6b26a), m.x - 10, m.y - 14, juce::Colour (0xffb2401f), m.x + 12, m.y + 16, false }); g.fillEllipse (m.x - 18, m.y - 18, 36, 36); g.setColour (plaster.withAlpha (0.75f)); juce::Path ring; ring.addEllipse (-34, -5, 68, 10); g.strokePath (ring, juce::PathStrokeType (1.4f), juce::AffineTransform::rotation (-0.35f).translated (m.x, m.y)); }       // a small red planet of its own
        g.setColour (juce::Colour (0xff57606e).withAlpha (0.16f)); for (float x = 330; x < w - 90; x += 92) for (int i = 0; i < 4; ++i) { const float r = 7 + 5 * (float) i; g.fillEllipse (x + 8 + 13 * (float) i, h - 82 - 7 * (float) i, r * 2.4f, r); }                               // smoke
        g.setColour (wall); for (float x = 250; x < w - 150; x += 46) { juce::Path t; t.startNewSubPath (x, h - 10); t.lineTo (x, h - 46); t.lineTo (x + 46, h - 28); t.lineTo (x + 46, h - 10); t.closeSubPath(); g.fillPath (t); }                     // the saw
        g.setColour (juce::Colour (0xffe9a04c).withAlpha (0.7f)); for (float x = 250; x < w - 150; x += 46) for (int i = 0; i < 3; ++i) if (d.nextFloat() < 0.75f) g.fillRect (x + 6 + 13 * (float) i, h - 22, 8.0f, 6.0f);
        for (float x = 330; x < w - 90; x += 92) { juce::Path s; s.startNewSubPath (x - 7, h - 10); s.lineTo (x - 4.5f, h - 62); s.lineTo (x + 4.5f, h - 62); s.lineTo (x + 7, h - 10); s.closeSubPath(); g.setGradientFill ({ juce::Colour (0xff3a4354), x - 6, 0, iron, x + 6, 0, false }); g.fillPath (s); g.setColour (juce::Colour (0xff4f86b8)); g.fillRect (x - 5.0f, h - 56, 10.0f, 2.0f); g.fillRect (x - 5.2f, h - 51, 10.4f, 2.0f); }
        // the bridge crane and its ladle on the left, the blast furnace on the right
        g.setColour (iron); g.fillRect (176.0f, h - 60, 112.0f, 5.0f); g.fillRect (182.0f, h - 60, 5.0f, 60.0f); g.fillRect (276.0f, h - 60, 5.0f, 60.0f); for (int i = 0; i < 8; ++i) { const float x = 188 + (float) i * 11; g.drawLine (x, h - 60, x + 5.5f, h - 67, 1.3f); g.drawLine (x + 5.5f, h - 67, x + 11, h - 60, 1.3f); } g.fillRect (188.0f, h - 68, 88.0f, 1.8f); g.fillRect (229.0f, h - 56, 1.6f, 14.0f);
        { juce::Path l; l.startNewSubPath (218, h - 42); l.lineTo (242, h - 42); l.lineTo (238, h - 26); l.lineTo (222, h - 26); l.closeSubPath(); g.setColour (juce::Colour (0xff39404d)); g.fillPath (l); g.setColour (juce::Colour (0xffffc36a)); g.fillRect (219.0f, h - 43, 22.0f, 2.4f); g.fillRect (241.0f, h - 41, 2.0f, 31.0f); }
        const float fx = w - 92; { juce::Path f; f.startNewSubPath (fx - 30, h - 10); f.lineTo (fx - 24, h - 34); f.lineTo (fx - 13, h - 66); f.lineTo (fx - 13, h - 82); f.lineTo (fx + 13, h - 82); f.lineTo (fx + 13, h - 66); f.lineTo (fx + 24, h - 34); f.lineTo (fx + 30, h - 10); f.closeSubPath(); g.setGradientFill ({ juce::Colour (0xff566176), fx - 26, 0, iron, fx + 26, 0, false }); g.fillPath (f); g.setColour (iron); g.drawLine (fx - 62, h - 10, fx - 12, h - 80, 3.0f); for (float yy : { h - 66, h - 50, h - 34 }) g.fillRect (fx - 26, yy, 52.0f, 2.2f); g.setColour (juce::Colour (0xffff9a3c)); g.fillEllipse (fx - 7, h - 27, 14, 14); g.setColour (juce::Colour (0xfffff0b8)); g.fillEllipse (fx - 3.5f, h - 23.5f, 7, 7); }
        g.setColour (iron); g.fillRect (0.0f, h - 10, w, 10.0f); g.setColour (juce::Colour (0xffe9873c).withAlpha (0.5f)); g.fillRect (fx - 20, h - 9, 130.0f, 2.0f); g.fillRect (150.0f, h - 9, 110.0f, 2.0f);
        g.setColour (ink); g.drawRect (all, 3); g.setColour (juce::Colour (0xff4f86b8)); g.drawRect (all.reduced (4), 1.6f); return;
    }
    if (city)
    {   // a harbour city by night, from the bridge to the tower
        juce::ColourGradient c (juce::Colour (0xff0b0b12), 0, 0, juce::Colour (0xffa8712c), 0, h, false); c.addColour (0.6, juce::Colour (0xff3a2818)); g.setGradientFill (c); g.fillRect (all); juce::Random d (1931);
        for (int i = 0; i < 70; ++i) { g.setColour (plaster.withAlpha (0.12f + 0.4f * d.nextFloat())); g.fillEllipse (d.nextFloat() * w, d.nextFloat() * h * 0.5f, 1.3f, 1.3f); }
        for (int layer = 0; layer < 2; ++layer)
        {
            const auto wall = layer == 0 ? juce::Colour (0xff4a331c) : juce::Colour (0xff14110f); float x = layer == 0 ? 0.0f : 0.0f;
            while (x < w)
            {
                const float bw = 24 + d.nextFloat() * 30, mid = 1 - 0.75f * std::abs (x / w - 0.62f), bh = (layer == 0 ? 26 + d.nextFloat() * 34 : 14 + d.nextFloat() * 30) * mid, y = h - 10 - bh; g.setColour (wall); g.fillRect (x, y, bw, bh + 10);
                if (d.nextFloat() < 0.6f) { g.fillRect (x + bw * 0.18f, y - 5, bw * 0.64f, 5.0f); g.fillRect (x + bw * 0.34f, y - 10, bw * 0.32f, 5.0f); if (d.nextFloat() < 0.4f) g.fillRect (x + bw * 0.5f - 0.7f, y - 20, 1.4f, 10.0f); }
                if (layer == 1) { g.setColour (lamp.withAlpha (0.75f)); for (float yy = y + 4; yy < h - 14; yy += 5) for (float xx = x + 4; xx < x + bw - 4; xx += 5) if (d.nextFloat() < 0.32f) g.fillRect (xx, yy, 2.0f, 2.6f); }
                x += bw + (layer == 0 ? 3.0f : 5.0f);
            }
        }
        // the tower with its clock, in steps
        const float tx = w - 128; for (int i = 0; i < 4; ++i) { const float tw = 58 - (float) i * 13, top = h - 34 - (float) i * 14; g.setColour (ink); g.fillRect (tx - tw / 2 - 1, top - 1, tw + 2, h - top); g.setGradientFill ({ brass, tx - tw / 2, 0, brassDark.darker (0.5f), tx + tw / 2, 0, false }); g.fillRect (tx - tw / 2, top, tw, h - top); g.setColour (ink.withAlpha (0.45f)); for (float xx = tx - tw / 2 + 5; xx < tx + tw / 2 - 2; xx += 6) g.fillRect (xx, top + 3, 1.6f, h - top); }
        g.setColour (brass); { juce::Path s; s.addTriangle (tx - 5, h - 76, tx + 5, h - 76, tx, h - 97); g.fillPath (s); } g.setColour (plaster); g.fillEllipse (tx - 8, h - 58, 16, 16); g.setColour (ink); g.drawEllipse (tx - 8, h - 58, 16, 16, 1.2f); g.drawLine (tx, h - 50, tx, h - 56, 1.2f); g.drawLine (tx, h - 50, tx + 4, h - 48, 1.2f);
        // the bridge on the left
        g.setColour (juce::Colour (0xff0c0b0c)); g.fillRect (0.0f, h - 18, 285.0f, 4.0f); for (float bx : { 62.0f, 214.0f }) { g.fillRect (bx - 8, h - 72, 4.0f, 72.0f); g.fillRect (bx + 4, h - 72, 4.0f, 72.0f); for (float yy : { h - 72, h - 54, h - 36 }) g.fillRect (bx - 8, yy, 16.0f, 3.0f); }
        { juce::Path cable; cable.startNewSubPath (0, h - 44); cable.quadraticTo (34, h - 52, 62, h - 72); cable.quadraticTo (138, h - 2, 214, h - 72); cable.quadraticTo (242, h - 34, 285, h - 18); g.strokePath (cable, juce::PathStrokeType (1.8f)); for (float xx = 74; xx < 208; xx += 9) { const float u = (xx - 138) / 76; g.fillRect (xx, h - 37 - 35 * u * u, 0.9f, 19 + 35 * u * u); } }
        g.setColour (juce::Colour (0xff0b0a0c)); g.fillRect (0.0f, h - 10, w, 10.0f); g.setColour (brass.withAlpha (0.35f)); for (int i = 0; i < 60; ++i) g.fillRect (d.nextFloat() * w, h - 9 + d.nextFloat() * 5, 8 + 14 * d.nextFloat(), 0.9f);
        g.setColour (ink); g.drawRect (all, 3); g.setColour (brass); g.drawRect (all.reduced (4), 1.6f); return;
    }
    auto ridge = [&] (float base, float tall, float stride, juce::Colour c, bool snow)
    {
        std::vector<P> top; for (float x = -stride; x < w + stride; x += stride * (0.6f + 0.7f * q.nextFloat())) { top.push_back ({ x, base - tall * (0.35f + 0.65f * q.nextFloat()) }); x += stride * (0.4f + 0.4f * q.nextFloat()); top.push_back ({ x, base - tall * 0.15f * q.nextFloat() }); }
        juce::Path p; p.startNewSubPath (-stride, h); for (auto t2 : top) p.lineTo (t2); p.lineTo (w + stride, h); p.closeSubPath(); g.setColour (c); g.fillPath (p);
        if (snow) for (size_t i = 2; i + 1 < top.size(); i += 2) { const auto a = top[i], l = a + (top[i - 1] - a) * 0.42f, r2 = a + (top[i + 1] - a) * 0.42f; juce::Path s; s.startNewSubPath (a); s.lineTo (r2); s.lineTo (a.x + (r2.x - a.x) * 0.45f, r2.y - 3); s.lineTo (a.x, (l.y + r2.y) * 0.5f + 4); s.lineTo (a.x + (l.x - a.x) * 0.45f, l.y - 3); s.lineTo (l); s.closeSubPath(); g.setColour (plaster.withAlpha (0.85f)); g.fillPath (s); }
    };
    if (polar)
    {
        ridge (h - 14, 62, 80, juce::Colour (0xff16394d), true); ridge (h - 4, 30, 60, juce::Colour (0xff0d2738), false);
        g.setColour (plaster); g.fillRect (0.0f, h - 13, w, 13.0f); g.setColour (juce::Colour (0xffa9cdd2)); g.fillRect (0.0f, h - 5, w, 5.0f);
        // the observatory hut, its mast and a row of firs
        const float hx = w - 190; g.setColour (ink); g.fillRect (hx, h - 34, 66.0f, 22.0f); g.fillRect (hx + 12, h - 46, 40.0f, 12.0f); { juce::Path d; d.addPieSegment (hx + 16, h - 62, 32, 32, -twoPi / 4, twoPi / 4, 0); g.fillPath (d); } g.setColour (lamp); for (int i = 0; i < 4; ++i) g.fillRect (hx + 8 + (float) i * 15, h - 28, 7.0f, 8.0f);
        g.setColour (ink); g.drawLine (hx + 88, h - 12, hx + 88, h - 92, 2); for (float s : { -1.0f, 1.0f }) g.drawLine (hx + 88, h - 86, hx + 88 + s * 22, h - 12, 1); g.setColour (rust); g.fillEllipse (hx + 85, h - 96, 6, 6);
        g.setColour (juce::Colour (0xff0a2029)); for (int i = 0; i < 26; ++i) { const float x = q.nextFloat() * (w - 230), s = 10 + q.nextFloat() * 14; for (int j = 0; j < 3; ++j) { juce::Path f; const float y = h - 10 - (float) j * s * 0.45f, m = s * (0.5f - 0.11f * (float) j); f.addTriangle (x - m, y, x + m, y, x, y - s * 0.8f); g.fillPath (f); } }
    }
    else
    {
        ridge (h - 26, 44, 90, juce::Colour (0xff43213a), false); ridge (h - 18, 26, 70, juce::Colour (0xff2a1730), false);
        // a viaduct, and the streamliner on it
        g.setColour (juce::Colour (0xff1c1222)); g.fillRect (0.0f, h - 22, w, 22.0f); g.setColour (juce::Colour (0xff6e3240)); for (float x = 10; x < w; x += 46) { juce::Path a; a.startNewSubPath (x, h); a.lineTo (x, h - 6); a.addCentredArc (x + 16, h - 6, 16, 10, 0, -twoPi / 4, twoPi / 4, false); a.lineTo (x + 32, h); a.closeSubPath(); g.fillPath (a); } g.setColour (brass); g.fillRect (0.0f, h - 23, w, 1.6f);
        const float nose = w - 84, y = h - 24; juce::Path t2; t2.startNewSubPath (nose - 520, y); t2.lineTo (nose - 520, y - 23); t2.lineTo (nose - 62, y - 23); t2.cubicTo (nose - 22, y - 23, nose - 4, y - 14, nose, y - 3); t2.lineTo (nose - 3, y); t2.closeSubPath();
        g.setColour (ink); g.strokePath (t2, juce::PathStrokeType (3)); g.setGradientFill ({ steel.brighter (0.3f), 0, y - 23, steelDark, 0, y, false }); g.fillPath (t2); g.setColour (rust); g.fillRect (nose - 520, y - 8, 512.0f, 3.0f); g.setColour (ink); g.fillRect (nose - 512, y - 18, 440.0f, 7.0f); g.setColour (lamp); for (float x = nose - 508; x < nose - 82; x += 13) g.fillRect (x, y - 17, 9.0f, 5.0f);
        g.setColour (ink); for (float x : { nose - 390, nose - 256, nose - 122 }) g.fillRect (x, y - 23, 2.4f, 23.0f); g.setColour (ink); { juce::Path s; s.startNewSubPath (nose - 58, y - 19); s.lineTo (nose - 44, y - 19); s.quadraticTo (nose - 30, y - 18, nose - 24, y - 12); s.lineTo (nose - 58, y - 12); s.closeSubPath(); g.fillPath (s); }
        g.setGradientFill ({ lamp.withAlpha (0.8f), nose, y, lamp.withAlpha (0.0f), nose + 84, y, false }); juce::Path beam; beam.addTriangle (nose - 4, y - 8, w, y - 18, w, y); g.fillPath (beam);
    }
    g.setColour (ink); g.drawRect (all, 3); g.setColour (polar ? iceLight : brass); g.drawRect (all.reduced (4), 1.6f);
}
void Vista::paint (juce::Graphics& g)
{
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor(), w = (float) getWidth(), h = (float) getHeight();
    if (still.isNull() || ! juce::approximatelyEqual (scale, stillScale)) { stillScale = scale; still = juce::Image (juce::Image::RGB, juce::roundToInt (w * scale), juce::roundToInt (h * scale), true); juce::Graphics q (still); q.addTransform (juce::AffineTransform::scale (scale)); paintStill (q); }
    g.drawImageTransformed (still, juce::AffineTransform::scale (1 / scale)); if (dark) return;
    juce::Graphics::ScopedSaveState save (g); g.reduceClipRegion (5, 5, getWidth() - 10, getHeight() - 10);
    for (const auto& n : lit)
    {
        if (n.level <= 0) continue;
        const float x = 330 + (w - 420) * juce::jlimit (0.0f, 1.0f, std::log2 (std::max (30.0f, n.hz) / 32.0f) / 6.2f), open = juce::jlimit (0.05f, 1.0f, std::log2 (std::max (40.0f, n.cutoff) / 40.0f) / 8.5f), bright = std::pow (juce::jlimit (0.0f, 1.0f, n.level), 0.45f);
        if (mill)
        {   // a flame over the chimney that is nearest
            const float cx = 330 + 92 * std::round (juce::jlimit (0.0f, 1.0f, (x - 330) / (w - 420)) * std::floor ((w - 421) / 92)) + 1.1f * ((float) (&n - lit.data()) - 7.5f), foot = h - 62, tall = 8 + 34 * open; juce::Path f; f.startNewSubPath (cx - 4, foot); f.quadraticTo (cx - 8, foot - tall * 0.45f, cx + 1, foot - tall); f.quadraticTo (cx + 8, foot - tall * 0.4f, cx + 4, foot); f.closeSubPath();
            g.setGradientFill ({ juce::Colour (0xfffff0b8).withAlpha (0.42f * bright), cx, foot, juce::Colour (0xffe2521c).withAlpha (0.06f * bright), cx, foot - tall, false }); g.fillPath (f); g.setColour (juce::Colour (0xffff9a3c).withAlpha (0.018f * bright)); g.fillEllipse (cx - 24, foot - tall * 0.5f - 24, 48, 48);
        }
        else if (shore)
        {
            const P sun (w * 0.5f, h - 26); const float a = juce::jlimit (-1.42f, 1.42f, ((x - 330) / (w - 420) - 0.5f) * 2.9f), len = 90 + 430 * open; juce::Path ray; ray.addTriangle (turned (sun, a, 30), turned (sun, a - 0.075f, len), turned (sun, a + 0.075f, len));
            juce::Graphics::ScopedSaveState sky2 (g); g.reduceClipRegion (5, 5, getWidth() - 10, getHeight() - 31); g.setGradientFill ({ juce::Colour (0xfffff6d8).withAlpha (0.95f * bright), sun.x, sun.y, juce::Colour (0xfffff0b0).withAlpha (0.0f), sun.x + std::sin (a) * len, sun.y - std::cos (a) * len, false }); g.fillPath (ray);
        }
        else if (city)
        {   // the lamps stand along the quay and lean outwards
            const float foot = h - 12, lean = (x / w - 0.5f) * 1.5f, len = 45 + 105 * open; const P base (x, foot), end (x + std::sin (lean) * len, foot - std::cos (lean) * len); const float wide = 5 + len * 0.10f; const P side (std::cos (lean) * wide, std::sin (lean) * wide);
            juce::Path beam; beam.startNewSubPath (base.x - 2, base.y); beam.lineTo (end - side); beam.lineTo (end + side); beam.lineTo (base.x + 2, base.y); beam.closeSubPath(); g.setGradientFill ({ lamp.withAlpha (0.78f * bright), base.x, base.y, lamp.withAlpha (0.0f), end.x, end.y, false }); g.fillPath (beam);
            g.setColour (juce::Colours::white.withAlpha (bright)); g.fillEllipse (base.x - 3.5f, base.y - 3.5f, 7, 7);
        }
        else if (polar)
        {
            const float foot = h - 44, tall = 30 + 92 * open; const auto top = glow.interpolatedWith (violet, 0.75f);
            for (int i = -6; i <= 6; ++i) { const float s = 1 - std::abs ((float) i) / 7.5f, cx = x + (float) i * 7.5f, y = foot + 5 * std::sin ((float) i * 0.8f), hgt = tall * (0.62f + 0.38f * std::cos ((float) i * 1.9f)); juce::ColourGradient c (glow.withAlpha (0.78f * bright * s), 0, y, top.withAlpha (0.0f), 0, y - hgt, false); c.addColour (0.45, glow.withAlpha (0.42f * bright * s)); g.setGradientFill (c); g.fillRect (cx - 3.4f, y - hgt, 6.8f, hgt); }
        }
        else
        {
            const P head (x, 34 + 34 * (1 - open)); const float size = 5 + 9 * bright, tail = 60 + 250 * open; for (int i = 0; i < 3; ++i) { const float s = 1 - 0.3f * (float) i; juce::Path p; p.startNewSubPath (head.x, head.y - size * s * 0.9f); p.lineTo (head.x - tail * (0.6f + 0.2f * (float) i), head.y - 15 + 11 * (float) i); p.lineTo (head.x, head.y + size * s * 0.9f); p.closeSubPath(); g.setGradientFill ({ lamp.withAlpha (0.55f * bright), head.x, head.y, rust.withAlpha (0.0f), head.x - tail, head.y, false }); g.fillPath (p); }
            g.setColour (lamp.withAlpha (0.25f)); g.fillEllipse (head.x - size * 1.7f, head.y - size * 1.7f, size * 3.4f, size * 3.4f); g.setColour (juce::Colours::white); star (g, head, size * 1.5f);
        }
    }
}

// ---------------------------------------------------------------- the keys
Shifter::Shifter (const Fonts& f) : fonts (f)
{
    setSliderStyle (RotaryVerticalDrag); setTextBoxStyle (NoTextBox, true, 0, 0); setTitle ("Transpose"); setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false);
    setTooltip ("Moves what you play up or down, a semitone at a time. Songs on the MIDI page play as written. Double-click the number to go back to 0");
}
void Shifter::mouseDown (const juce::MouseEvent& e) { pressed = side (e.position); if (pressed != 0) turnTo (juce::jlimit (getMinimum(), getMaximum(), getValue() + pressed)); repaint(); }
void Shifter::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const int v = juce::roundToInt (getValue()); g.setColour (ink); g.fillRect (r); g.setColour (brass); g.drawRect (r, 1.4f);
    g.setColour (plaster); g.setFont (Fonts::of (fonts.label, 14.5f)); g.drawText ("Transpose", r.withTrimmedTop (9).withHeight (16), juce::Justification::centred, false);
    const RF dial (9, 32, r.getWidth() - 18, 43); g.setGradientFill ({ plaster, 0, dial.getY(), v == 0 ? stone : lamp, 0, dial.getBottom(), false }); g.fillRect (dial); g.setColour (brassDark); g.drawRect (dial, 1.4f);
    g.setColour (ink); g.setFont (Fonts::of (fonts.title, 31)); g.drawText ((v > 0 ? "+" : "") + juce::String (v), dial.translated (0, 1), juce::Justification::centred, false);
    for (int w : { -1, 1 })
    {
        const auto b = button (w); const bool can = w < 0 ? v > juce::roundToInt (getMinimum()) : v < juce::roundToInt (getMaximum()); g.setColour (pressed == w ? brass : over == w && can ? lamp : plaster.withMultipliedAlpha (can ? 1.0f : 0.45f)); g.fillRect (b);
        g.setColour (ink); const auto c = b.getCentre(); g.fillRect (RF (15, 3).withCentre (c)); if (w > 0) g.fillRect (RF (3, 15).withCentre (c));
    }
}

Keys::Keys (juce::MidiKeyboardState& s, const Fonts& f) : juce::MidiKeyboardComponent (s, horizontalKeyboard), fonts (f)
{
    setAvailableRange (28, 88); setScrollButtonsVisible (false); setLowestVisibleKey (28); setBlackNoteLengthProportion (0.62f); setKeyPressBaseOctave (4); setVelocity (0.75f, true); setTitle ("Keyboard");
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

SynthoriumEditor::SynthoriumEditor (SynthoriumProcessor& p) : AudioProcessorEditor (&p), processor (p), dome (p.getSky()), vista (p.getAnalog(), p.getDuo()), keys (p.keys, fonts)
{
    setLookAndFeel (&look); emblem = juce::Drawable::parseSVGPath (emblemPath);
    addAndMakeVisible (content);
    back.owner = this; back.setInterceptsMouseClicks (false, false); back.setBufferedToImage (true); content.addAndMakeVisible (back);
    juce::StringArray factory; std::map<int, juce::String> headings; for (int i = 0; i < processor.getNumPresets(); ++i) { if (i == 0 || processor.getPresetSynth (i) != processor.getPresetSynth (i - 1)) headings[i] = SynthoriumProcessor::getSynthName (processor.getPresetSynth (i)); factory.add (processor.getPresetName (i)); }
    presets = std::make_unique<ufx::PresetBar> (processor, "The Synthorium", factory, [this] (int i) { processor.applyPreset (i); }, headings); content.addAndMakeVisible (*presets);
    content.addAndMakeVisible (dome); content.addAndMakeVisible (vista); content.addAndMakeVisible (keys); keys.setTooltip ("Play with the mouse: lower on a key is harder. Or use a MIDI keyboard"); content.addAndMakeVisible (shifter); attachments.push_back (std::make_unique<SA> (processor.apvts, "transpose", shifter));

    for (int i = 0; i < synthCount; ++i) chooser.addItem (SynthoriumProcessor::getSynthName (i), i + 1);
    chooser.setTitle ("Synth"); chooser.setTooltip ("Which synth you play. The Constellation '82 is all bells, strings and tines. The Comet '82 plays one note at a time, for basses and leads. The Aurora '84 plays six, for pads, strings and brass. The Meridian '81 plays eight, with two oscillators for each: the big one. The Solstice '77 has two complete synths under every key and feels how you press each one. The Vulcan '80 stacks up to thirty-two oscillators on a key: the heavy one");
    chooser.onChange = [this] { if (const int i = chooser.getSelectedId() - 1; i >= 0 && i != processor.getSynth()) { processor.chooseSynth (i); presets->forget(); step(); } }; content.addAndMakeVisible (chooser);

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

    list (boxes[range], "a_range", "Range", "The pitch of the oscillators, named after organ pipes: 8' is as played, 16' an octave lower");
    list (boxes[subShape], "a_subshape", "Sub shape", "The square wave under the note: one octave down, two down, or two down and thinner");
    list (boxes[widthFrom], "a_pwmfrom", "Width moved by", "What moves the width of the pulse, as far as Motion lets it");
    list (boxes[waveShape], "a_lfoshape", "Wave shape", "The shape of the slow wave behind the vibrato, the filter's Wave and the pulse's Motion");
    list (boxes[bass], "a_bass", "Bass", "Lifts or thins out the low end, before the ensemble");
    list (boxes[loudness], "a_gate", "Loudness", "Envelope: the loudness follows Rise, Fall, Hold and Let Go. Gate: the note is simply on while the key is down");
    list (boxes[arp], "a_arp", "Arpeggio", "Plays the keys you hold one after the other"); list (boxes[arpSpeed], "a_arprate", "Arpeggio speed", "In time with the song (120 beats a minute without one), or with the slow wave");
    list (boxes[ensemble], "a_ensemble", "Ensemble", "The wide stereo chorus: I is slow, II is quicker, both together shimmer");
    list (boxes[range2], "a_range2", "Second range", "The pitch of the second oscillator. Slow makes it a slow wave that only moves the first one, through Cross");
    list (boxes[wave2], "a_wave2", "Second wave", "The shape of the second oscillator"); list (boxes[sync], "a_sync", "Sync", "The second oscillator starts the first one over at every turn. Then move the first with Sweep for a tearing sound");
    list (boxes[slope], "a_slope", "Slope", "24 dB is round and dark, 12 dB is open and airy"); list (boxes[span], "a_span", "Arpeggio octaves", "Over how many octaves the arpeggio climbs");
    list (boxes[feet1], "d1_feet", "First half's range", "The pitch of the first half, named after organ pipes: 8' is as played"); list (boxes[feet2], "d2_feet", "Second half's range", "The pitch of the second half, named after organ pipes: 8' is as played");
    list (boxes[shape], "d_shape", "Slow wave shape", "The shape of the slow wave"); content.addAndMakeVisible (boxes[keysHow]); boxes[keysHow].setTitle ("Keys");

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

    auto dial = [&] (const char* id, const char* name, const char* help, std::function<juce::String (double)> text) { knob (id, name, help, 46, std::move (text)); dials.add (knobs.removeAndReturn (knobs.size() - 1)); };
    auto hertz = [] (double v) { return v >= 1000 ? juce::String (v / 1000, 2) + " kHz" : juce::String (v, v < 10 ? 1 : 0) + " Hz"; }; auto cents = [] (double v) { return juce::String (v, v < 10 ? 1 : 0) + " cents"; };
    dial ("a_saw", "Saw", "The sawtooth: bright and full", percent); dial ("a_pulse", "Pulse", "The pulse wave: hollow when Width is 50%, thin and reedy when it is more", percent);
    dial ("a_sub", "Sub", "A square wave below the note, for weight", percent); dial ("a_noise", "Noise", "Wind, steam and breath", percent);
    dial ("a_width", "Width", "How wide the pulse is", percent); dial ("a_pwm", "Motion", "How far the width moves", percent);
    dial ("a_lforate", "Speed", "How fast the slow wave is", [] (double v) { return juce::String (v, v < 1 ? 2 : 1) + " Hz"; }); dial ("a_lfodelay", "Delay", "How long the slow wave waits after you begin to play", [] (double v) { return juce::String (v, 2) + " s"; }); dial ("a_vibrato", "Vibrato", "How far the slow wave moves the pitch. The mod wheel adds more", cents);
    dial ("a_cutoff", "Cutoff", "How bright: the filter lets through what lies below this", hertz); dial ("a_res", "Resonance", "Sings along at the cutoff, and at the far right whistles by itself", percent); dial ("a_env", "Envelope", "How far the envelope opens the filter, or closes it when turned to the left", percent);
    dial ("a_lfofilter", "Wave", "How far the slow wave moves the filter", percent); dial ("a_follow", "Key Follow", "Opens the filter for higher notes", percent); dial ("a_touch", "Touch", "How much playing harder makes it brighter and louder", percent);
    dial ("a_attack", "Rise", "How slowly a note comes in", time); dial ("a_decay", "Fall", "How slowly it falls to Hold", time); dial ("a_sustain", "Hold", "How much stays while the key is down", percent); dial ("a_release", "Let Go", "How slowly a note goes after you let go", time);
    dial ("a_glide", "Glide", "Slides from the last note to the next", time); dial ("a_life", "Drift", "Every note has a circuit of its own, and no two are quite alike. This sets how much you hear of that", percent);
    dial ("a_level2", "Level", "How loud the second oscillator is", percent); dial ("a_fine", "Fine Tune", "Tunes the second oscillator away from the first, so that they beat", [] (double v) { return (v > 0 ? "+" : "") + juce::String (v, std::abs (v - std::round (v)) > 0.01 ? 1 : 0) + " cents"; });
    dial ("a_cross", "Cross", "The second oscillator bends the first: a little growls, a lot rings like metal", percent); dial ("a_pitchenv", "Sweep", "How far the filter's envelope moves the pitch of the first oscillator", [] (double v) { return (v > 0 ? "+" : "") + juce::String (v, std::abs (v - std::round (v)) > 0.01 ? 1 : 0) + " st"; });
    dial ("a_fattack", "Rise", "How slowly the filter opens", time); dial ("a_fdecay", "Fall", "How slowly it closes to Hold", time); dial ("a_fsustain", "Hold", "How far it stays open while the key is down", percent); dial ("a_frelease", "Let Go", "How slowly it closes after you let go", time);
    dial ("a_spread", "Spread", "Tunes the circuits on one key apart, so that they grind and swirl", cents); dial ("a_places", "Width", "Gives every circuit its own place from left to right", percent);

    const juce::Colour caps[] { juce::Colour (0xffd2603f), juce::Colour (0xffcf9a3a), juce::Colour (0xff2f6f78), juce::Colour (0xff27486a), juce::Colour (0xff8a4a5c), juce::Colour (0xff5b6b3c) };
    auto bar = [&] (const juce::String& id, const juce::String& label, const juce::String& help, int unit, juce::Colour c)
    {
        auto* b = bars.add (new Drawbar (label, help, c, fonts)); content.addAndMakeVisible (b); attachments.push_back (std::make_unique<SA> (st, id, *b)); b->setTitle (st.getParameter (id)->getName (60));
        b->textFromValueFunction = [unit] (double v) { switch (unit) { case 1: return v >= 1000 ? juce::String (v / 1000, 1) + "k" : juce::String (v, v < 10 ? 1 : 0); case 2: return v >= 1000 ? juce::String (v / 1000, 1) + " s" : juce::String (juce::roundToInt (v)) + " ms"; case 3: return juce::String (std::abs (v) < 0.04 ? 0.0 : v, 1); case 4: return juce::String (juce::roundToInt (v)); case 5: return juce::String (std::abs (v) < 0.05 ? 0.0 : v, 1); default: return juce::String (juce::roundToInt (v)); } };
        b->updateText(); b->setDoubleClickReturnValue (true, st.getParameter (id)->convertFrom0to1 (st.getParameter (id)->getDefaultValue()));
    };
    for (const char* h : { "d1_", "d2_" }) for (const auto& b : halfBars()) bar (juce::String (h) + b.id, b.label, b.help, b.unit, caps[b.group]);
    for (const auto& b : wholeBars()) bar (juce::String ("d_") + b.id, b.label, b.help, b.unit, caps[b.group]);
    bar ("warmth", "Warmth", "The amplifier it leaves through: from clean to round and rich", 0, caps[0]); bar ("chorus", "Chorus", "Two slow copies, one on each side", 0, caps[0]); bar ("room", "Room", "The hall it plays in", 0, caps[0]); bar ("level", "Level", "How loud it all is", 5, caps[0]);

    setResizable (true, true); setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 2, baseH * 2); getConstrainer()->setFixedAspectRatio ((double) baseW / baseH);
    player.setTooltip ("Plays the song on the synth you have chosen. Turn the knobs while it plays"); player.onClick = [this] { processor.playSong (! processor.isSongPlaying()); step(); };
    recorder.setTooltip ("Counts one bar, then writes down what you play until you press Stop. A MIDI keyboard, the mouse and the letter keys of your computer all work"); recorder.onClick = [this] { if (processor.isRecording()) processor.playSong (false); else { showSong (true, paperTall); paper.startRecording(); } step(); };
    recorder.setColour (juce::TextButton::buttonColourId, brick); recorder.setColour (juce::TextButton::textColourOffId, plaster);
    midiPage.setTooltip ("The notes: open a MIDI file, change it, save it, or drag it into your DAW. You can also drop a MIDI file on the window"); midiPage.onClick = [this] { showSong (! paper.isVisible(), paperTall); };
    for (auto* b : { &player, &recorder, &midiPage }) content.addAndMakeVisible (b);
    space.onPress = [this] { return paper.spaceBar(); }; paper.onClose = [this] { showSong (false, paperTall); }; paper.onHeight = [this] { showSong (true, ! paperTall); }; paper.onRecord = [this] { if (keys.isShowing()) keys.grabKeyboardFocus(); }; content.addChildComponent (paper);
    step(); setSize (baseW, baseH); startTimerHz (24);
}
SynthoriumEditor::~SynthoriumEditor() { stopTimer(); setLookAndFeel (nullptr); }

void SynthoriumEditor::showSong (bool shown_, bool tall)
{
    paperTall = tall; paper.setTall (tall); paper.setBounds (14, 74, baseW - 28, tall ? 556 : 288); paper.setVisible (shown_); if (shown_) { paper.toFront (false); paper.move(); }
}
bool SynthoriumEditor::keyPressed (const juce::KeyPress& k) { return paper.isVisible() && ! paper.ours() && k.isKeyCode (juce::KeyPress::spaceKey) && paper.spaceBar(); }        // in a DAW, also while the keyboard has the keys
void SynthoriumEditor::parentHierarchyChanged() { AudioProcessorEditor::parentHierarchyChanged(); space.watch (paper.ours() && getParentComponent() != nullptr ? getTopLevelComponent() : nullptr); }

void SynthoriumEditor::step()
{
    const bool on = processor.isSongPlaying(), taking = processor.isRecording(); auto say = [] (juce::TextButton& b, const char* words) { if (b.getButtonText() != words) b.setButtonText (words); };
    say (player, on && ! taking ? "Stop" : "Play"); player.setEnabled (! taking); say (recorder, taking ? "Stop" : "Record"); if (paper.isVisible()) paper.move();
    if (const int s = processor.getSynth(); s != synth) showSynth (s);
    if (synth != constellation) { vista.move(); return; }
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

void SynthoriumEditor::showSynth (int s)
{
    synth = s; const bool stars = s == constellation, north = s == aurora, iron = s == vulcan, big = s == meridian || iron, duo = s == solstice; chooser.setSelectedId (s + 1, juce::dontSendNotification); shown[0] = -1;
    for (auto* c : std::initializer_list<juce::Component*> { &dome, &boards[0], &boards[1], &mode, &octave }) c->setVisible (stars);
    for (int i = 0; i < 16; ++i) knobs[i]->setVisible (stars);
    for (int i = 0; i < dials.size(); ++i) dials[i]->setVisible (! stars && ! duo && (big ? i != 2 && (iron || i < 29) : i < 21));
    for (auto* b : bars) b->setVisible (duo);
    for (int i = 0; i < boxCount; ++i) boxes[i].setVisible (duo ? i >= feet1 || i == keysHow : ! stars && i < feet1 && (i == arp || i == arpSpeed ? ! north : i == subShape ? s == comet : i == bass ? s != comet : i == ensemble ? north : i >= range2 ? big : true));
    for (int i = 16; i < 20; ++i) knobs[i]->setVisible (! duo && (i != 17 || ! north));
    vista.setVisible (! stars); vista.show (s);
    keysLink.reset(); boxes[keysHow].clear (juce::dontSendNotification); boxes[keysHow].addItemList (s != comet ? juce::StringArray { north ? "Six Notes" : "Eight Notes", "All on One" } : juce::StringArray { "Strike Anew", "Tied" }, 1); if (iron) { boxes[keysHow].clear (juce::dontSendNotification); boxes[keysHow].addItemList (dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("a_stack"))->choices, 1); } keysLink = std::make_unique<CA> (processor.apvts, iron ? "a_stack" : "a_keys", boxes[keysHow]);
    boxes[keysHow].setTooltip (iron ? "How many circuits play each key. Each has two oscillators, so All on One is thirty-two at once. Four on Each plays four notes, the first two play eight" : s != comet ? "Chords, or all the circuits stacked on one note, tuned slightly apart by Drift" : "Strike Anew: every key starts the envelope again. Tied: a key played before the last is let go carries on");
    const Knob::Tone tone = stars ? Knob::Tone { brass, brassDark, night } : north ? Knob::Tone { iceLight, iceDark, juce::Colour (0xff0d2f3a) } : iron ? Knob::Tone { juce::Colour (0xffb9c2cc), juce::Colour (0xff4b5663), juce::Colour (0xff10141b) } : big ? Knob::Tone { brass, brassDark, juce::Colour (0xff15110e) } : Knob::Tone { steel, steelDark, wine };
    for (auto* k : knobs) k->setTone (tone);
    for (auto* k : dials) k->setTone (tone);
    paper.setTone (stars ? SongView::Tone { juce::Colour (0xff1d3a4f), brass } : north ? SongView::Tone { juce::Colour (0xff174854), iceLight } : iron ? SongView::Tone { juce::Colour (0xff232a35), juce::Colour (0xff4f86b8) } : big ? SongView::Tone { juce::Colour (0xff4a3212), brass } : duo ? SongView::Tone { juce::Colour (0xff1d4a5e), juce::Colour (0xffd2603f) } : SongView::Tone { juce::Colour (0xff5c1f1c), steel });
    if (getWidth() > 0) { place(); back.repaint(); }
}

void SynthoriumEditor::paintBars (juce::Graphics& g)
{
    g.setGradientFill ({ juce::Colour (0xff1d4a5e), 0, 0, juce::Colour (0xff122b3a), 0, (float) baseH, false }); g.fillAll(); g.setColour (plaster.withAlpha (0.05f)); for (int j = 0; j < 12; ++j) for (int i = 0; i < 40; ++i) { juce::Path w; w.addCentredArc ((float) i * 28 + (float) (j % 2) * 14, 172.0f + (float) j * 42, 14, 11, 0, -twoPi / 4, twoPi / 4, true); g.strokePath (w, juce::PathStrokeType (2)); }      // waves
    struct Group { int from, count; const char* name; }; const std::vector<Group> half { { 0, 4, "Waves" }, { 4, 3, "Width" }, { 7, 2, "High Pass" }, { 9, 2, "Low Pass" }, { 11, 5, "Filter Envelope" }, { 16, 5, "Loudness" } }, whole { { 0, 4, "Both Halves" }, { 4, 4, "Slow Wave" }, { 8, 4, "Ring Modulator" }, { 12, 2, "Touch" }, { 14, 2, "Pressure" }, { 16, 3, "Playing" }, { 19, 4, "The Way Out" } };
    for (int i = 0; i < 3; ++i)
    {
        const RF r (14, 170 + (float) i * 154, (float) baseW - 28, 148); panel (g, r, i == 1 ? stone.brighter (0.25f) : plaster, juce::Colour (0xffd2603f)); g.setColour (ink); g.setFont (Fonts::of (fonts.title, 20)); g.drawText (i == 0 ? "First Half" : i == 1 ? "Second Half" : "The Whole", RF (32, r.getY() + 10, 120, 22), juce::Justification::centredLeft, false);
        const float gap = i < 2 ? 44.0f : 40.0f; for (const auto& q : i < 2 ? half : whole)
        {
            const float x = 156 + (float) q.from * gap, w = (float) q.count * gap; g.setColour (brick); g.setFont (Fonts::of (fonts.label, 13.5f)); g.drawText (q.name, RF (x - 14, r.getY() + 9, w + 28, 14), juce::Justification::centred, false); if (q.from > 0) { g.setColour (ink.withAlpha (0.22f)); g.fillRect (x - 0.5f, r.getY() + 14, 1.0f, 122.0f); }
        }
    }
    g.setColour (ink); g.setFont (Fonts::of (fonts.label, 13.5f)); auto tag = [&] (const char* s, int b) { g.drawText (s, boxes[b].getBounds().toFloat().translated (0, -14).withHeight (14).withWidth (110), juce::Justification::centredLeft, false); }; tag ("Range", feet1); tag ("Range", feet2); tag ("Keys", keysHow); tag ("Slow Wave", shape);
}

juce::Rectangle<float> SynthoriumEditor::panelAt (int i) const { const bool big = this->big(); return { i % 2 ? 622.0f : 14.0f, (big ? 184.0f : 254.0f) + (float) (i / 2) * (big ? 114.0f : 126.0f), i % 2 ? 464.0f : 600.0f, big ? 108.0f : 120.0f }; }

void SynthoriumEditor::paintAnalog (juce::Graphics& g)
{
    const bool north = synth == aurora, iron = synth == vulcan, big = this->big(); const auto blue = juce::Colour (0xff5f9bd0); const auto accent = iron ? blue : north ? iceLight : brass, fill = iron ? juce::Colour (0xff1a1f28) : north ? juce::Colour (0xff174854) : big ? juce::Colour (0xff6b4717) : juce::Colour (0xff7c2722), other = iron ? juce::Colour (0xff2b323d) : north ? juce::Colour (0xff1c3553) : big ? juce::Colour (0xff28231f) : juce::Colour (0xff33303a);
    g.setGradientFill (iron ? juce::ColourGradient (juce::Colour (0xff11151c), 0, 0, juce::Colour (0xff4a2618), 0, (float) baseH, false) : big ? juce::ColourGradient (juce::Colour (0xff141110), 0, 0, juce::Colour (0xff33240f), 0, (float) baseH, false) : north ? juce::ColourGradient (polarNight, 0, 0, juce::Colour (0xff163d4a), 0, (float) baseH, false) : juce::ColourGradient (juce::Colour (0xff201a26), 0, 0, juce::Colour (0xff40211f), 0, (float) baseH, false)); g.fillAll();
    if (north) { g.setColour (accent.withAlpha (0.05f)); for (int i = 0; i < 28; ++i) for (int j = 0; j < 16; ++j) star (g, { 20.0f + (float) i * 40 + (float) (j % 2) * 20, 240.0f + (float) j * 34 }, 9); }
    else if (iron) { g.setColour (plaster.withAlpha (0.05f)); for (int i = 0; i < 24; ++i) { const float x = (float) i * 48; g.drawLine (x, 180, x + 48, 640, 3.0f); g.drawLine (x + 48, 180, x, 640, 3.0f); } }        // girders
    else if (big) { g.setColour (brass.withAlpha (0.06f)); for (int i = 0; i < 46; ++i) g.fillRect (4.0f + (float) i * 24, 180.0f, 8.0f, 460.0f); }
    else { g.setColour (steel.withAlpha (0.05f)); for (int i = 0; i < 40; ++i) g.fillRect (0.0f, 236.0f + (float) i * 14, (float) baseW, 3.0f); }        // snow stars, the pillars of a tower, or speed lines
    const char* const six[] { "Oscillators", "Slow Wave", "Filter", "Envelope", "Playing", "The Way Out" }; const char* const eight[] { "First Oscillator", "Second Oscillator", "Filter", "Filter Envelope", "Slow Wave", "Loudness Envelope", "Playing", "The Way Out" };
    for (int i = 0; i < panelCount(); ++i)
    {
        const RF row = panelAt (i); panel (g, row, (i / 2 + i) % 2 ? other : fill, accent.withAlpha (0.55f)); if (synth == comet) for (int j = 0; j < 3; ++j) { g.setColour (steel.withAlpha (0.16f)); g.fillRect (row.getX() + 146, row.getBottom() - 16 + (float) j * 3, row.getWidth() - 160, 1.0f); }
        if (iron)
        {   // a rivet at the top, and blue and cream pinstripes where nothing else is
            const P q (row.getRight() - 20, row.getY() + 12); g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (q.x - 3, q.y - 2, 6, 6); g.setGradientFill ({ juce::Colour (0xffc8d0d8), q.x - 2, q.y - 2, juce::Colour (0xff5a6470), q.x + 2, q.y + 2, false }); g.fillEllipse (q.x - 2.8f, q.y - 2.8f, 5.6f, 5.6f);
            if (i == 3 || i == 4 || i == 5 || i == 7) for (int j = 0; j < 3; ++j) { g.setColour (j == 1 ? plaster.withAlpha (0.55f) : blue.withAlpha (0.8f)); g.fillRect (row.getX() + 18, row.getBottom() - 30 + (float) j * 4, 122.0f, 1.5f); }        // where there is room
        }
        g.setColour (iron ? plaster : big ? lamp : accent.brighter (0.2f)); g.setFont (Fonts::of (fonts.title, 19)); g.drawText ((big ? eight : six)[i], RF (row.getX() + 18, row.getY() + (big ? 7 : 9), 160, 20), juce::Justification::centredLeft, false);
    }
    g.setColour (plaster); g.setFont (Fonts::of (fonts.label, 13.5f)); const char* const tags[] { "Range", "Sub", "Width Moved By", "Shape", "Bass", "Loudness", "Keys", "Arpeggio", "Speed", "Ensemble", "Range", "Wave", "Sync", "Slope", "Octaves" };
    for (int i = 0; i < boxCount; ++i) if (boxes[i].isVisible()) g.drawText (tags[i], boxes[i].getBounds().toFloat().translated (0, -14).withHeight (14).withWidth (120), juce::Justification::centredLeft, false);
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

void SynthoriumEditor::paintStars (juce::Graphics& g)
{
    paintCard (g, { 14, 80, 300, 262 }, 0); paintCard (g, { (float) baseW - 314, 80, 300, 262 }, 1);
    // the steps under the dome, with the instrument's name
    for (int i = 0; i < 3; ++i) { const float q = (float) (2 - i) * 9; const RF s (332 + q, 321 + (float) i * 9, (float) baseW - 664 - 2 * q, 10); g.setColour (i == 1 ? plaster : stone); g.fillRect (s); g.setColour (ink); g.drawRect (s, 1.2f); }
    const RF plate (baseW * 0.5f - 112, 321, 224, 26); g.setColour (ink); g.fillRect (plate.translated (1, 3)); g.setGradientFill ({ lamp, 0, plate.getY(), brass, 0, plate.getBottom(), false }); g.fillRect (plate); g.setColour (ink); g.drawRect (plate, 1.6f); g.drawRect (plate.reduced (4), 0.8f); g.setFont (Fonts::of (fonts.title, 20)); g.drawText ("Constellation '82", plate.translated (0, 1), juce::Justification::centred, false);

    panel (g, { 14, 354, (float) baseW - 28, 130 }, brick.darker (0.25f), lamp.withAlpha (0.5f)); panel (g, { 14, 494, 650, 130 }, juce::Colour (0xff1d3a4f), lamp.withAlpha (0.4f)); panel (g, { 674, 494, (float) baseW - 688, 130 }, juce::Colour (0xff1d3a4f), lamp.withAlpha (0.4f));
    g.setColour (plaster); g.setFont (Fonts::of (fonts.label, 14.5f)); auto tag = [&] (const char* t, const juce::Component& c) { g.drawText (t, RF ((float) c.getX(), (float) c.getY() - 17, 130, 16), juce::Justification::centredLeft, false); }; tag ("Voices", mode); tag ("Second Octave", octave);
}

void SynthoriumEditor::paintBack (juce::Graphics& g)
{
    const bool stars = synth <= constellation; if (synth == solstice) paintBars (g); else if (! stars) paintAnalog (g);
    else { g.setGradientFill ({ juce::Colour (0xff101c30), 0, 0, dusk.darker (0.35f), 0, (float) baseH, false }); g.fillAll();
    { g.setColour (brass.withAlpha (0.07f)); for (int i = 0; i < 25; ++i) { const float b = ((float) i / 12 - 1) * 1.5f; juce::Path ray; const P o (baseW * 0.5f, 330); ray.addTriangle (o, turned (o, b - 0.03f, 900), turned (o, b + 0.03f, 900)); g.fillPath (ray); } }      // a sunburst behind the dome
    }
    // the frieze over the door
    g.setColour (plaster); g.fillRect (0, 0, baseW, 58); g.setColour (ink); g.fillRect (0, 58, baseW, 3); g.setColour (synth == aurora ? iceDark : synth == comet ? rust : synth == meridian ? brassDark : synth == vulcan ? juce::Colour (0xff4f86b8) : synth == solstice ? juce::Colour (0xffd2603f) : brass); g.fillRect (0, 61, baseW, 5); g.setColour (ink); g.fillRect (0, 66, baseW, 2);
    g.setFont (Fonts::of (fonts.title, 41)); g.setColour (brass.withAlpha (0.55f)); g.drawText ("The Synthorium", 24, 9, 400, 46, juce::Justification::centredLeft, false); g.setColour (ink); g.drawText ("The Synthorium", 22, 7, 400, 46, juce::Justification::centredLeft, false);
    if (stars) paintStars (g);

    const auto k = keys.getBounds().toFloat(); g.setColour (ink); g.fillRect (k.expanded (8, 7)); g.setColour (brass); g.drawRect (k.expanded (8, 7), 1.4f); g.setColour (brick); g.fillRect (k.getX(), k.getY() - 4, k.getWidth(), 4.0f);
    g.setColour (plaster); g.fillPath (emblem, emblem.getTransformToScaleToFit ({ 1022, 646, 44, 44 }, true)); g.setFont (Fonts::of (fonts.title, 17)); g.drawText ("Umberfield", 994, 694, 100, 20, juce::Justification::centred, false); g.setFont (Fonts::of (fonts.label, 13)); g.drawText ("Audio", 994, 713, 100, 16, juce::Justification::centred, false);
}

void SynthoriumEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW)); content.setBounds (0, 0, baseW, baseH); place(); back.setBounds (content.getLocalBounds()); back.repaint();
}
void SynthoriumEditor::place()
{
    player.setBounds (252, 15, 52, 29); recorder.setBounds (308, 15, 64, 29); midiPage.setBounds (376, 15, 52, 29); chooser.setBounds (442, 15, 152, 29); vista.setBounds (14, 76, baseW - 28, synth == solstice ? 88 : big() ? 102 : 170);
    presets->setBounds (604, 15, baseW - 624, 29); dome.setBounds (330, 72, baseW - 660, 272);
    boards[0].setBounds (34, 122, 260, 29); boards[1].setBounds (baseW - 294, 122, 260, 29);
    const float top[10] { 76, 192, 296, 398, 500, 602, 704, 806, 908, 1012 }; for (int i = 0; i < 10; ++i) knobs[i]->placeAt (top[i], i == 0 ? 401.0f : 402.0f);
    mode.setBounds (32, 526, 118, 26); octave.setBounds (32, 580, 118, 26);
    const float left[6] { 202, 284, 366, 448, 530, 610 }; for (int i = 0; i < 6; ++i) knobs[10 + i]->placeAt (left[i], 542);
    const float right[4] { 730, 828, 926, 1024 }; for (int i = 0; i < 4; ++i) knobs[16 + i]->placeAt (right[i], 542);
    shifter.setBounds (16, 637, 86, 124); keys.setBounds (118, 644, 860, 110); keys.setKeyWidth (860.0f / 36.0f);
    if (synth <= constellation) return;
    if (synth == solstice)
    {
        for (int i = 0; i < bars.size(); ++i) { const int row = std::min (2, i / 21), n = i - row * 21; const float gap = row < 2 ? 44.0f : 40.0f; bars[i]->setBounds (RF (156 + (float) n * gap, 194 + (float) row * 154, gap, 118).toNearestInt()); }
        boxes[feet1].setBounds (32, 230, 108, 23); boxes[feet2].setBounds (32, 384, 108, 23); boxes[keysHow].setBounds (32, 535, 114, 22); boxes[shape].setBounds (32, 575, 114, 22); return;
    }
    if (big())
    {
        auto put = [&] (int i, int x, int row, int line) { boxes[i].setBounds (x, 184 + row * 114 + (line == 0 ? 41 : 77), 122, 21); }; auto turn = [&] (std::initializer_list<int> which, float x, float gap, int row) { int n = 0; for (int i : which) dials[i]->placeAt (x + (float) n++ * gap, 226.0f + (float) row * 114); };
        put (range, 32, 0, 0); put (widthFrom, 32, 0, 1); put (range2, 640, 0, 0); put (wave2, 640, 0, 1); boxes[sync].setBounds (994, 225, 74, 21); put (slope, 32, 1, 0); put (bass, 32, 1, 1); put (waveShape, 32, 2, 0); put (loudness, 640, 2, 0);
        put (keysHow, 32, 3, 0); put (span, 32, 3, 1); put (arp, 176, 3, 0); put (arpSpeed, 176, 3, 1);
        turn ({ 0, 1, 3, 4, 5, 24 }, 198, 75, 0); turn ({ 21, 22, 23 }, 800, 76, 0); turn ({ 9, 10, 11, 12, 13, 14 }, 198, 75, 1); turn ({ 25, 26, 27, 28 }, 810, 80, 1); turn ({ 6, 7, 8 }, 273, 130, 2); turn ({ 15, 16, 17, 18 }, 810, 80, 2); if (synth == vulcan) turn ({ 29, 30, 20, 19 }, 352, 74, 3); else turn ({ 19, 20 }, 400, 110, 3);
        for (int i = 0; i < 4; ++i) knobs[16 + i]->placeAt (810 + (float) i * 80, 568); return;
    }
    auto box = [&] (int i, int x, int y) { boxes[i].setBounds (x, y, 122, 23); }; const bool north = synth == aurora;
    box (range, 32, 298); if (north) box (widthFrom, 32, 339); else { box (subShape, 32, 339); box (widthFrom, 640, 339); }
    box (waveShape, 640, 298); box (bass, 32, 424); box (loudness, 640, 424); box (keysHow, 32, 550); box (ensemble, 176, 550); box (arp, 176, 550); box (arpSpeed, 176, 591);
    auto line = [&] (int from, int n, float x, float gap, float y) { for (int i = 0; i < n; ++i) dials[from + i]->placeAt (x + (float) i * gap, y); };
    line (0, 6, 198, 75, 298); line (6, 3, 830, 96, 298); line (9, 6, 198, 75, 424); line (15, 4, 810, 80, 424); line (19, 2, 400, 110, 550);
    if (north) { const float x[] { 830, 0, 926, 1022 }; for (int i = 0; i < 4; ++i) if (i != 1) knobs[16 + i]->placeAt (x[i], 550); } else for (int i = 0; i < 4; ++i) knobs[16 + i]->placeAt (810 + (float) i * 80, 550);
}
