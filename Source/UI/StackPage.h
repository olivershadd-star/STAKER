#pragma once
#include "AppContext.h"
#include "../Effects.h"

namespace emp
{
// ---------------------------------------------------------------- une ligne
class LineRow : public juce::Component,
                public juce::DragAndDropTarget
{
public:
    LineRow (AppContext& c, int index);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    void mouseDown (const juce::MouseEvent&) override;

    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override { dragOver = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { dragOver = false; repaint(); }
    void itemDropped (const SourceDetails&) override;

    float level = 0;

private:
    LineState& ls();
    AppContext& ctx;
    const int index;
    juce::Slider vol, pitch, pan;
    juce::TextButton muteB { "M" }, soloB { "S" }, swipeB, clearB;
    bool dragOver = false;
};

// ---------------------------------------------------------------- les 16 lignes
class StackView : public juce::Component
{
public:
    explicit StackView (AppContext& c);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    void updateLevels();
private:
    AppContext& ctx;
    juce::OwnedArray<LineRow> rows;
};

// ---------------------------------------------------------------- panneau d'effets
class FxPanel : public juce::Component
{
public:
    explicit FxPanel (AppContext& c);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
private:
    struct Slot : public juce::Component
    {
        Slot (FxPanel& o, int i);
        void paint (juce::Graphics&) override;
        void resized() override;
        void refresh();
        FxPanel& owner;
        const int index;
        juce::ComboBox type;
        juce::ToggleButton on;
        juce::Slider knobs[kFxParams];
        juce::Label names[kFxParams];
    };
    AppContext& ctx;
    juce::OwnedArray<Slot> slots;
    friend struct Slot;
};

// ---------------------------------------------------------------- commande texte
class CommandBar : public juce::Component
{
public:
    explicit CommandBar (AppContext& c);
    void paint (juce::Graphics&) override;
    void resized() override;
    void run (const juce::String& text);
private:
    AppContext& ctx;
    juce::TextEditor input;
    juce::TextButton micB, goB;
    juce::OwnedArray<juce::TextButton> chips;
};
}
