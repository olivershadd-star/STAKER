#pragma once
#include "AppContext.h"

namespace emp
{
// Page 3 : 8 pads (A–H) pour essayer les enchaînements à l'oreille,
// bouton Capture, grille du morceau (4 lignes × 32 pas).
class BlocksPage : public juce::Component
{
public:
    explicit BlocksPage (AppContext& c);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    void tick();
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

    std::function<void()> onTransportChanged;

private:
    juce::Rectangle<int> padRect (int i) const;
    juce::Rectangle<int> gridArea() const;
    juce::Rectangle<int> cellRect (int row, int colIndex) const;
    void capture();
    void placeAt (juce::Point<int> p, bool erase);

    AppContext& ctx;
    juce::TextButton captureB, songB, clearB;
    int lastCol = -2, lastQueued = -2, lastBlock = -2;
    int dragRow = -1;
    bool dragErase = false;
};
}
