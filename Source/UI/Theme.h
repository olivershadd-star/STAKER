#pragma once
#include "../Model.h"

namespace emp
{
namespace col
{
    const juce::Colour bg      { 0xff111113 };
    const juce::Colour side    { 0xff17171a };
    const juce::Colour panel   { 0xff1b1b1f };
    const juce::Colour panel2  { 0xff24242a };
    const juce::Colour cell    { 0xff1f1f24 };
    const juce::Colour border  { 0xff2e2e35 };
    const juce::Colour border2 { 0xff3a3a42 };
    const juce::Colour text    { 0xffededed };
    const juce::Colour muted   { 0xff9a9aa3 };
    const juce::Colour dim     { 0xff6f6f78 };
    const juce::Colour amber   { 0xfff5a524 };
    const juce::Colour amberDk { 0xff5a4520 };
    const juce::Colour amberBg { 0xff2a2418 };
    const juce::Colour blue    { 0xff5aa9e6 };
    const juce::Colour blueLt  { 0xff8cc4f0 };
    const juce::Colour blueBg  { 0xff1b2530 };
    const juce::Colour rec     { 0xffe5484d };
}

juce::Font uiFont (float h, bool bold = false);
juce::Font monoFont (float h, bool bold = false);
juce::Colour blockColour (int block);

class EmpLook : public juce::LookAndFeel_V4
{
public:
    EmpLook();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int w, int h, juce::TextEditor&) override;
};

// Petit bouton plat : "primary" = orange, "accent" = bleu, "outline" = contour bleu
void styleButton (juce::TextButton& b, const juce::String& kind = "normal");
}
