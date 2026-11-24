#pragma once
#include "AppContext.h"

namespace emp
{
// Volet gauche : dossiers par instrument, recherche, pré-écoute, glisser-déposer
class LibraryPanel : public juce::Component,
                     private juce::ListBoxModel,
                     private juce::ChangeListener
{
public:
    explicit LibraryPanel (AppContext& c);
    ~LibraryPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

private:
    // ListBoxModel
    int getNumRows() override { return shown.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    juce::var getDragSourceDescription (const juce::SparseSet<int>& rows) override;
    juce::String getTooltipForRow (int row) override;

    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void rebuild();

    struct RoleRow { juce::String id, label; int count = 0; };

    class Roles : public juce::Component
    {
    public:
        explicit Roles (LibraryPanel& p) : owner (p) {}
        void paint (juce::Graphics&) override;
        void mouseUp (const juce::MouseEvent&) override;
        LibraryPanel& owner;
    };

    AppContext& ctx;
    juce::TextEditor search;
    juce::ToggleButton oneShots { "One-shots" };
    Roles roles { *this };
    juce::ListBox list;
    juce::Array<LoopInfo> all, shown;
    juce::Array<RoleRow> roleRows;
    juce::String role = "*";
    juce::String playingPath;
    int lastSize = -1;
};
}
