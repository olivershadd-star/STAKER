#pragma once
#include "AppContext.h"

namespace emp
{
// Page 2 : 16 lignes × 16 pas, une page par mesure du cycle
class SequencerPage : public juce::Component
{
public:
    explicit SequencerPage (AppContext& c);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    void tick();                      // tête de lecture

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    enum class BarState { Start, Restart, Continue, Silence };
    juce::Array<BarState> overview (const LineState&, int cycleBars) const;
    juce::Rectangle<int> gridArea() const;
    juce::Rectangle<int> cellRect (int line, int step) const;
    bool hitCell (juce::Point<int>, int& line, int& step) const;

    // barre d'édition du pas sélectionné (beat juggling)
    struct JuggleBar : public juce::Component
    {
        explicit JuggleBar (SequencerPage& o);
        void paint (juce::Graphics&) override;
        void resized() override;
        void refresh();
        SequencerPage& owner;
        juce::ComboBox src, move;
        juce::Slider pos, amount, deckA, deckB;
        juce::ToggleButton rev { T ("Arrière") };
    };
    void select (int line, int globalStep);
    StepData* selected();
    void edited();                     // le pas sélectionné a changé

    AppContext& ctx;
    JuggleBar jbar { *this };
    int selLine = -1, selStep = -1;
    juce::TextButton barB[kMaxBars], resetB;
    int bar = 0;
    int lastStep = -2;
    bool painting = false, paintValue = false;
    int paintLine = -1;
    static constexpr int labelW = 230, overviewW = 170, rowH = 40;
};
}
