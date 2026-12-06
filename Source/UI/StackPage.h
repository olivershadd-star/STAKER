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
// 4 emplacements par ligne ; chaque emplacement montre tous les réglages de l'effet
// choisi (potards, listes, interrupteurs), dans une colonne qui défile.
class FxPanel : public juce::Component
{
public:
    explicit FxPanel (AppContext& c);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

private:
    struct Cell : public juce::Component
    {
        Cell (FxPanel& o, int slot, int param);
        void resized() override;
        void paint (juce::Graphics&) override;
        void refresh();
        FxPanel& owner;
        const int slot, param;
        juce::Slider knob;
        juce::ComboBox choice;
        juce::ToggleButton toggle;
        juce::String name;
        FxParam::Kind kind = FxParam::Knob;
    };
    struct Slot : public juce::Component
    {
        Slot (FxPanel& o, int i);
        void paint (juce::Graphics&) override;
        void resized() override;
        void refresh();
        int preferredHeight (int width) const;
        FxPanel& owner;
        const int index;
        juce::ComboBox type;
        juce::ToggleButton on;
        juce::OwnedArray<Cell> cells;
        juce::String builtType = "?";
    };
    void layoutContent();
    FxSlot& slotData (int i);
    const FxType* typeOf (int i);

    AppContext& ctx;
    juce::Viewport view;
    juce::Component content;
    juce::OwnedArray<Slot> slots;
    friend struct Slot;
    friend struct Cell;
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
