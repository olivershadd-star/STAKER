#include "TopBar.h"

namespace emp
{
// ------------------------------------------------------------------ TempoBox
TempoBox::TempoBox (AppContext& c) : ctx (c)
{
    addChildComponent (editor);
    editor.setFont (monoFont (20.0f, true));
    editor.setJustification (juce::Justification::centred);
    editor.setInputRestrictions (6, "0123456789.,");
    editor.onReturnKey = [this]
    {
        setBpm (editor.getText().replaceCharacter (',', '.').getDoubleValue(), true);
        editor.setVisible (false);
    };
    editor.onEscapeKey = [this] { editor.setVisible (false); };
    editor.onFocusLost = [this] { editor.setVisible (false); };
    setTooltip (T ("Tempo maître : glisse vers le haut ou le bas, molette, ou double-clic pour taper"));
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

void TempoBox::setBpm (double v, bool commitNow)
{
    if (v < 40 || v > 300) return;
    ctx.project.bpm = std::round (v * 10.0) / 10.0;
    if (commitNow) ctx.commit(); else repaint();
}

void TempoBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (col::bg);
    g.fillRoundedRectangle (r, 8);
    g.setColour (col::border);
    g.drawRoundedRectangle (r, 8, 1);
    auto t = getLocalBounds().reduced (10, 0);
    g.setColour (col::amber);
    g.setFont (monoFont (22.0f, true));
    g.drawText (juce::String (ctx.project.bpm, 1), t.removeFromLeft (t.getWidth() - 38), juce::Justification::centredRight);
    g.setColour (col::muted);
    g.setFont (uiFont (13.0f));
    g.drawText ("BPM", t, juce::Justification::centredRight);
}

void TempoBox::mouseDown (const juce::MouseEvent&) { dragStart = ctx.project.bpm; }
void TempoBox::mouseDrag (const juce::MouseEvent& e)
{
    const double step = e.mods.isShiftDown() ? 0.02 : 0.25;
    setBpm (std::round (dragStart - e.getDistanceFromDragStartY() * step), false);
}
void TempoBox::mouseUp (const juce::MouseEvent&) { if (ctx.project.bpm != dragStart) ctx.commit(); }
void TempoBox::mouseDoubleClick (const juce::MouseEvent&)
{
    editor.setText (juce::String (ctx.project.bpm, 1), false);
    editor.setVisible (true);
    editor.grabKeyboardFocus();
    editor.selectAll();
}
void TempoBox::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    setBpm (ctx.project.bpm + (w.deltaY > 0 ? 1 : -1), true);
}

// ------------------------------------------------------------------ TopBar
TopBar::TopBar (AppContext& c) : ctx (c), tempo (c)
{
    tabs[0].setButtonText ("Empileur");
    tabs[1].setButtonText (T ("Séquenceur"));
    tabs[2].setButtonText ("Blocs");
    for (int i = 0; i < 3; ++i)
    {
        styleButton (tabs[i], "tab");
        tabs[i].setClickingTogglesState (false);
        tabs[i].onClick = [this, i] { if (onPage) onPage (i); };
        addAndMakeVisible (tabs[i]);
    }

    playB.setButtonText (juce::String::fromUTF8 ("\xe2\x96\xb6"));
    pauseB.setButtonText (juce::String::fromUTF8 ("\xe2\x9d\x9a\xe2\x9d\x9a"));
    stopB.setButtonText (juce::String::fromUTF8 ("\xe2\x96\xa0"));
    styleButton (playB, "primary");
    styleButton (pauseB);
    styleButton (stopB);
    playB.setTooltip (T ("Lecture (barre d'espace)"));
    pauseB.setTooltip ("Pause");
    stopB.setTooltip ("Stop");
    playB.onClick = [this] { if (onPlay) onPlay(); };
    pauseB.onClick = [this] { if (onPause) onPause(); };
    stopB.onClick = [this] { if (onStop) onStop(); };
    addAndMakeVisible (playB);
    addAndMakeVisible (pauseB);
    addAndMakeVisible (stopB);
    addAndMakeVisible (tempo);

    cycleL.setFont (uiFont (14.0f));
    cycleL.setColour (juce::Label::textColourId, col::muted);
    addAndMakeVisible (cycleL);

    for (int i = 0; i < kBlocks; ++i)
    {
        blockB[i].setButtonText (blockLetter (i));
        styleButton (blockB[i]);
        blockB[i].setColour (juce::TextButton::buttonOnColourId, col::amber);
        blockB[i].setTooltip (T ("Éditer le bloc ") + blockLetter (i));
        blockB[i].onClick = [this, i]
        {
            ctx.project.editBlock = i;
            ctx.commit();
        };
        addAndMakeVisible (blockB[i]);
    }
    copyB.setButtonText ("Copier vers");
    styleButton (copyB);
    copyB.setTooltip (T ("Copie le bloc en cours dans un autre bloc (pour faire une variante)"));
    copyB.onClick = [this]
    {
        juce::PopupMenu m;
        for (int i = 0; i < kBlocks; ++i)
            if (i != ctx.project.editBlock)
                m.addItem (i + 1, T ("Bloc ") + blockLetter (i) + (ctx.project.blocks[(size_t) i].isEmpty() ? T (" (vide)") : T (" (sera remplacé)")));
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (copyB), [this] (int r)
        {
            if (r <= 0) return;
            ctx.project.blocks[(size_t) (r - 1)] = ctx.project.current();
            ctx.say (T ("Bloc ") + blockLetter (ctx.project.editBlock) + T (" copié dans ") + blockLetter (r - 1));
            ctx.project.editBlock = r - 1;
            ctx.commit();
        });
    };
    addAndMakeVisible (copyB);

    wavB.setButtonText ("Export WAV");
    styleButton (wavB, "outline");
    wavB.onClick = [this] { if (onExportWav) onExportWav(); };
    ablB.setButtonText ("Projet Ableton");
    styleButton (ablB, "accent");
    ablB.onClick = [this] { if (onExportAbleton) onExportAbleton(); };
    menuB.setButtonText (juce::String::fromUTF8 ("\xe2\x98\xb0"));
    styleButton (menuB);
    menuB.setTooltip (T ("Réglages : bibliothèque, modèle Ableton, audio, projets"));
    menuB.onClick = [this] { if (onMenu) onMenu(); };
    addAndMakeVisible (wavB);
    addAndMakeVisible (ablB);
    addAndMakeVisible (menuB);
}

void TopBar::paint (juce::Graphics& g)
{
    g.fillAll (col::panel);
    g.setColour (col::border);
    g.fillRect (0, getHeight() - 1, getWidth(), 1);
    g.setColour (col::text);
    g.setFont (uiFont (18.0f, true));
    g.drawText ("EMPILEUR", 16, 13, 140, 24, juce::Justification::centredLeft);
    g.setColour (col::muted);
    g.setFont (uiFont (12.0f));
    g.drawText ("ANKS Labs", 17, 37, 140, 18, juce::Justification::centredLeft);
    // fond des onglets
    auto tb = tabs[0].getBounds().getUnion (tabs[2].getBounds()).expanded (4);
    g.setColour (col::bg);
    g.fillRoundedRectangle (tb.toFloat(), 8);
    if (page != 2)
    {
        g.setColour (col::muted);
        g.setFont (uiFont (13.0f));
        g.drawText ("Blocs", blockB[0].getX() - 44, 0, 40, getHeight(), juce::Justification::centredRight);
    }
}

void TopBar::resized()
{
    auto r = getLocalBounds().reduced (10, 12);
    r.removeFromLeft (165);
    const int tabW[] = { 90, 104, 72 };
    for (int i = 0; i < 3; ++i) tabs[i].setBounds (r.removeFromLeft (tabW[i]).reduced (2, 2));
    r.removeFromLeft (14);
    playB.setBounds (r.removeFromLeft (42)); r.removeFromLeft (5);
    pauseB.setBounds (r.removeFromLeft (42)); r.removeFromLeft (5);
    stopB.setBounds (r.removeFromLeft (42)); r.removeFromLeft (10);
    tempo.setBounds (r.removeFromLeft (132)); r.removeFromLeft (10);

    menuB.setBounds (r.removeFromRight (42)); r.removeFromRight (6);
    ablB.setBounds (r.removeFromRight (124)); r.removeFromRight (6);
    wavB.setBounds (r.removeFromRight (page == 2 ? 130 : 100)); r.removeFromRight (12);
    if (page != 2)
    {
        copyB.setBounds (r.removeFromRight (92)); r.removeFromRight (6);
        for (int i = kBlocks; --i >= 0;) { blockB[i].setBounds (r.removeFromRight (30).reduced (0, 4)); r.removeFromRight (3); }
        r.removeFromRight (44);
    }
    cycleL.setBounds (r);
    cycleL.setVisible (r.getWidth() > 90);
}

void TopBar::refresh (int p)
{
    if (p != page) { page = p; resized(); }
    for (int i = 0; i < 3; ++i) tabs[i].setToggleState (i == page, juce::dontSendNotification);
    for (int i = 0; i < kBlocks; ++i)
    {
        blockB[i].setToggleState (i == ctx.project.editBlock, juce::dontSendNotification);
        blockB[i].setVisible (page != 2);
        blockB[i].setColour (juce::TextButton::textColourOffId, ctx.project.blocks[(size_t) i].isEmpty() ? col::dim : col::text);
    }
    copyB.setVisible (page != 2);
    wavB.setButtonText (page == 2 ? T ("WAV du morceau") : T ("Export WAV"));
    playB.setToggleState (ctx.engine.isPlaying(), juce::dontSendNotification);

    if (page == 2)
        cycleL.setText ("", juce::dontSendNotification);
    else
    {
        const auto& b = ctx.project.current();
        juce::String s = T ("Bloc ") + blockLetter (ctx.project.editBlock) + T (" · cycle ") + juce::String (b.cycleBars()) + " mes.";
        const int st = ctx.engine.uiStep.load();
        if (ctx.engine.isPlaying() && st >= 0)
            s << T ("  ·  ") << (st / kStepsPerBar + 1) << "." << (st % kStepsPerBar) / 4 + 1;
        cycleL.setText (s, juce::dontSendNotification);
    }
    repaint();
}
}
