#include <JuceHeader.h>
#include "UI/MainComponent.h"

// Empileur — ANKS Labs
// Empileur de loops : 16 lignes, 4 effets par ligne, séquenceur, blocs A–H,
// export WAV et projet Ableton.

class EmpileurApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Empileur"; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise (const juce::String&) override { window = std::make_unique<MainWindow>(); }
    void shutdown() override { window = nullptr; }
    void systemRequestedQuit() override { quit(); }

    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow() : DocumentWindow ("Empileur - ANKS Labs", juce::Colour (0xff111113), DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new emp::MainComponent(), true);
            setResizable (true, true);
            setResizeLimits (1280, 760, 4000, 3000);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }
        void closeButtonPressed() override { JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

private:
    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION (EmpileurApp)
