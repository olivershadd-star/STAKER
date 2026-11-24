#pragma once
#include "AppContext.h"

namespace emp
{
// Case de tempo : glisser vers le haut/bas, molette, double-clic pour taper
class TempoBox : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit TempoBox (AppContext& c);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void resized() override { editor.setBounds (getLocalBounds().reduced (4)); }
private:
    void setBpm (double v, bool commitNow);
    AppContext& ctx;
    double dragStart = 0;
    juce::TextEditor editor;
};

class TopBar : public juce::Component
{
public:
    explicit TopBar (AppContext& c);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh (int page);

    std::function<void (int)> onPage;
    std::function<void()> onPlay, onPause, onStop, onExportWav, onExportAbleton, onMenu;

private:
    AppContext& ctx;
    juce::TextButton tabs[3], playB, pauseB, stopB, blockB[kBlocks], copyB, wavB, ablB, menuB;
    TempoBox tempo;
    juce::Label cycleL;
    int page = 0;
};
}
