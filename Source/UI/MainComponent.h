#pragma once
#include "AppContext.h"
#include "TopBar.h"
#include "LibraryPanel.h"
#include "StackPage.h"
#include "SequencerPage.h"
#include "BlocksPage.h"

namespace emp
{
// Zoom de l'interface : 0 = automatique (s'adapte à l'écran), sinon en %
void applyZoom();
void fitWindowToScreen (juce::Component& window);

class MainComponent : public juce::Component,
                      public juce::DragAndDropContainer,
                      private juce::ChangeListener,
                      private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void saveSession();

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void setPage (int p);
    void refreshAll();
    void showMenu();
    void exportWav();
    void exportAbleton();
    void runJob (const juce::String& title, std::function<juce::String (std::function<void (double)>)> job);
    void togglePlay();

    EmpLook look;
    AppContext ctx;
    juce::AudioDeviceManager devices;
    juce::AudioSourcePlayer player;

    TopBar top { ctx };
    LibraryPanel library { ctx };
    StackView stack { ctx };
    FxPanel fx { ctx };
    CommandBar command { ctx };
    SequencerPage sequencer { ctx };
    BlocksPage blocks { ctx };
    juce::TooltipWindow tooltips { this, 600 };

    int page = 0;
    int ticks = 0;
    bool cacheReady = false;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::File lastExportDir;
};
}
