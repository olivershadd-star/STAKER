#include <JuceHeader.h>
#include "UI/MainComponent.h"

// Stacker — ANKS Labs
// Stacker de loops : 16 lignes, 4 effets par ligne, séquenceur, blocs A–H,
// export WAV et projet Ableton.

class StackerApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Stacker"; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise (const juce::String&) override { window = std::make_unique<MainWindow>(); }
    void shutdown() override { window = nullptr; }
    void systemRequestedQuit() override { quit(); }

    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow() : DocumentWindow ("Stacker - ANKS Labs", juce::Colour (0xff111113), DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            emp::applyZoom();                         // l'interface se met à l'échelle de l'écran
            setContentOwned (new emp::MainComponent(), true);
            setResizable (true, true);
            emp::fitWindowToScreen (*this);           // jamais plus grande que l'écran
            setVisible (true);
        }
        void closeButtonPressed() override { JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

private:
    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION (StackerApp)
