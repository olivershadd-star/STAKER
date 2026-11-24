#include "Theme.h"

namespace emp
{
juce::Font uiFont (float h, bool bold)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}

juce::Font monoFont (float h, bool bold)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, bold ? juce::Font::bold : juce::Font::plain));
}

juce::Colour blockColour (int b)
{
    static const juce::uint32 c[] = { 0xfff5a524, 0xffe0b860, 0xff5aa9e6, 0xff8cc4f0, 0xffc98a2e, 0xffe8c27a, 0xff7fb3d9, 0xffb8b8c0 };
    return juce::Colour (c[juce::jlimit (0, 7, b)]);
}

EmpLook::EmpLook()
{
    setColour (juce::ResizableWindow::backgroundColourId, col::bg);
    setColour (juce::TextButton::buttonColourId, col::panel2);
    setColour (juce::TextButton::buttonOnColourId, col::amber);
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::TextButton::textColourOnId, col::bg);
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::TextEditor::backgroundColourId, col::bg);
    setColour (juce::TextEditor::textColourId, col::text);
    setColour (juce::TextEditor::outlineColourId, col::border2);
    setColour (juce::TextEditor::focusedOutlineColourId, col::amber);
    setColour (juce::TextEditor::highlightColourId, col::amber.withAlpha (0.35f));
    setColour (juce::CaretComponent::caretColourId, col::amber);
    setColour (juce::ComboBox::backgroundColourId, col::bg);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::outlineColourId, col::border2);
    setColour (juce::ComboBox::arrowColourId, col::muted);
    setColour (juce::PopupMenu::backgroundColourId, col::panel);
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::amber);
    setColour (juce::PopupMenu::highlightedTextColourId, col::bg);
    setColour (juce::ListBox::backgroundColourId, col::side);
    setColour (juce::ScrollBar::thumbColourId, col::border2);
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TooltipWindow::backgroundColourId, col::panel2);
    setColour (juce::TooltipWindow::textColourId, col::text);
    setColour (juce::TooltipWindow::outlineColourId, col::border2);
    setColour (juce::AlertWindow::backgroundColourId, col::panel);
    setColour (juce::AlertWindow::textColourId, col::text);
    setColour (juce::AlertWindow::outlineColourId, col::border2);
    setColour (juce::ToggleButton::textColourId, col::text);
    setColour (juce::ToggleButton::tickColourId, col::amber);
    setColour (juce::ToggleButton::tickDisabledColourId, col::muted);
    setColour (juce::ProgressBar::backgroundColourId, col::panel2);
    setColour (juce::ProgressBar::foregroundColourId, col::amber);

    auto scheme = getDarkColourScheme();
    scheme.setUIColour (ColourScheme::windowBackground, col::panel);
    scheme.setUIColour (ColourScheme::widgetBackground, col::panel2);
    scheme.setUIColour (ColourScheme::menuBackground, col::panel);
    scheme.setUIColour (ColourScheme::outline, col::border2);
    scheme.setUIColour (ColourScheme::defaultText, col::text);
    scheme.setUIColour (ColourScheme::defaultFill, col::amber);
    scheme.setUIColour (ColourScheme::highlightedText, col::bg);
    scheme.setUIColour (ColourScheme::highlightedFill, col::amber);
    scheme.setUIColour (ColourScheme::menuText, col::text);
    setColourScheme (scheme);
}

void styleButton (juce::TextButton& b, const juce::String& kind)
{
    b.getProperties().set ("kind", kind);
    if (kind == "primary")
    {
        b.setColour (juce::TextButton::buttonColourId, col::amber);
        b.setColour (juce::TextButton::textColourOffId, col::bg);
    }
    else if (kind == "accent")
    {
        b.setColour (juce::TextButton::buttonColourId, col::blue);
        b.setColour (juce::TextButton::textColourOffId, col::bg);
    }
    else if (kind == "outline")
    {
        b.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b.setColour (juce::TextButton::textColourOffId, col::blueLt);
    }
    else if (kind == "rec")
    {
        b.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffff8a8e));
    }
    else if (kind == "tab")
    {
        b.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b.setColour (juce::TextButton::buttonOnColourId, col::amber);
    }
    else
    {
        b.setColour (juce::TextButton::buttonColourId, col::panel2);
        b.setColour (juce::TextButton::textColourOffId, col::text);
    }
    b.setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void EmpLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bgc, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const auto kind = b.getProperties()["kind"].toString();
    auto c = b.getToggleState() ? b.findColour (juce::TextButton::buttonOnColourId) : bgc;
    if (over) c = c.isTransparent() ? col::panel2.withAlpha (0.6f) : c.brighter (0.08f);
    if (down) c = c.darker (0.15f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 6.0f);
    if (kind == "outline" && ! b.getToggleState()) { g.setColour (col::blue); g.drawRoundedRectangle (r, 6.0f, 1.0f); }
    else if (kind == "rec") { g.setColour (col::rec); g.drawRoundedRectangle (r, 6.0f, 1.2f); }
    else if (kind == "normal" && ! b.getToggleState()) { g.setColour (col::border2); g.drawRoundedRectangle (r, 6.0f, 1.0f); }
}

void EmpLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.findColour (b.getToggleState() ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId)
                  .withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.4f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 2), juce::Justification::centred, 1);
}

juce::Font EmpLook::getTextButtonFont (juce::TextButton& b, int h)
{
    const auto kind = b.getProperties()["kind"].toString();
    return uiFont (juce::jmin (15.0f, h * 0.45f), kind == "primary" || kind == "accent" || b.getToggleState());
}

void EmpLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    const float d = (float) juce::jmin (w, h) - 4.0f;
    juce::Rectangle<float> r ((float) x + (w - d) * 0.5f, (float) y + (h - d) * 0.5f, d, d);
    g.setColour (col::bg);
    g.fillEllipse (r);
    g.setColour (col::border2);
    g.drawEllipse (r, 2.0f);
    const float a = start + pos * (end - start);
    juce::Path arc;
    arc.addCentredArc (r.getCentreX(), r.getCentreY(), d * 0.5f + 0.5f, d * 0.5f + 0.5f, 0, start, a, true);
    g.setColour (col::amber.withAlpha (0.55f));
    g.strokePath (arc, juce::PathStrokeType (2.0f));
    const float len = d * 0.32f;
    juce::Point<float> c = r.getCentre();
    juce::Point<float> p0 (c.x + std::sin (a) * (d * 0.5f - 3 - len), c.y - std::cos (a) * (d * 0.5f - 3 - len));
    juce::Point<float> p1 (c.x + std::sin (a) * (d * 0.5f - 3), c.y - std::cos (a) * (d * 0.5f - 3));
    g.setColour (col::amber);
    g.drawLine ({ p0, p1 }, 2.2f);
}

void EmpLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style == juce::Slider::LinearBar)
    {
        g.setColour (col::bg);
        g.fillRoundedRectangle ((float) x, (float) y, (float) w, (float) h, 4.0f);
        g.setColour (col::border2);
        g.drawRoundedRectangle ((float) x + 0.5f, (float) y + 0.5f, (float) w - 1, (float) h - 1, 4.0f, 1.0f);
        g.setColour (col::text);
        g.setFont (monoFont (13.0f));
        g.drawText (s.getTextFromValue (s.getValue()), x, y, w, h, juce::Justification::centred);
        return;
    }
    // barre de volume
    const float cy = (float) y + h * 0.5f;
    juce::Rectangle<float> track ((float) x, cy - 3, (float) w, 6);
    g.setColour (col::border);
    g.fillRoundedRectangle (track, 3);
    g.setColour (s.isEnabled() ? col::amber : col::dim);
    g.fillRoundedRectangle (track.withWidth (juce::jmax (0.0f, pos - (float) x)), 3);
}

void EmpLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    juce::Rectangle<float> r (0, 0, (float) w, (float) h);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r.reduced (0.5f), 5);
    g.setColour (col::border2);
    g.drawRoundedRectangle (r.reduced (0.5f), 5, 1);
    juce::Path p;
    const float ax = (float) w - 14, ay = (float) h * 0.5f;
    p.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (col::muted);
    g.fillPath (p);
}

juce::Font EmpLook::getComboBoxFont (juce::ComboBox&) { return uiFont (14.0f, true); }
juce::Font EmpLook::getPopupMenuFont() { return uiFont (14.0f); }
juce::Font EmpLook::getLabelFont (juce::Label& l) { return l.getFont(); }

void EmpLook::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor& e)
{
    g.setColour (e.findColour (juce::TextEditor::backgroundColourId));
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 6);
}

void EmpLook::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& e)
{
    g.setColour (e.hasKeyboardFocus (true) ? col::amber : col::border2);
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1, (float) h - 1, 6, 1);
}
}
