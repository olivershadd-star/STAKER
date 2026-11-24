#include "SequencerPage.h"

namespace emp
{
SequencerPage::SequencerPage (AppContext& c) : ctx (c)
{
    for (int i = 0; i < kMaxBars; ++i)
    {
        barB[i].setButtonText (juce::String (i + 1));
        styleButton (barB[i]);
        barB[i].onClick = [this, i] { bar = i; repaint(); refresh(); };
        addAndMakeVisible (barB[i]);
    }
    resetB.setButtonText (T ("Tout réinitialiser"));
    styleButton (resetB);
    resetB.setTooltip (T ("Remet les départs automatiques sur toutes les lignes du bloc"));
    resetB.onClick = [this]
    {
        for (auto& l : ctx.block().lines) l.stepsEdited = false;
        ctx.block().refreshAutoSteps();
        ctx.commit();
    };
    addAndMakeVisible (resetB);
}

juce::Rectangle<int> SequencerPage::gridArea() const
{
    return getLocalBounds().reduced (20, 0).withTrimmedTop (92).withTrimmedBottom (40);
}

juce::Rectangle<int> SequencerPage::cellRect (int line, int step) const
{
    auto g = gridArea();
    const int x0 = g.getX() + labelW;
    const int w = g.getWidth() - labelW - overviewW;
    const float cw = w / 16.0f;
    const int rh = juce::jlimit (24, rowH, (g.getHeight() - 22) / kLines);
    const int y = g.getY() + 22 + line * rh;
    const int x = x0 + juce::roundToInt (step * cw);
    const int x2 = x0 + juce::roundToInt ((step + 1) * cw);
    return { x + 2, y + 2, x2 - x - 4, rh - 4 };
}

bool SequencerPage::hitCell (juce::Point<int> p, int& line, int& step) const
{
    for (int l = 0; l < kLines; ++l)
        for (int s = 0; s < 16; ++s)
            if (cellRect (l, s).expanded (2).contains (p)) { line = l; step = s; return true; }
    return false;
}

juce::Array<SequencerPage::BarState> SequencerPage::overview (const LineState& l, int cycleBars) const
{
    juce::Array<BarState> out;
    int remaining = 0;
    const int loopSteps = juce::jmax (1, l.bars) * kStepsPerBar;
    for (int b = 0; b < cycleBars; ++b)
    {
        bool autoHit = false, extraHit = false, playedAny = remaining > 0;
        for (int s = b * kStepsPerBar; s < (b + 1) * kStepsPerBar; ++s)
        {
            if (l.steps[(size_t) s])
            {
                if (s % loopSteps == 0) autoHit = true; else extraHit = true;
                remaining = loopSteps;
                playedAny = true;
            }
            if (remaining > 0) --remaining;
        }
        out.add (extraHit ? BarState::Restart : autoHit ? BarState::Start : playedAny ? BarState::Continue : BarState::Silence);
    }
    return out;
}

void SequencerPage::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    const auto& block = ctx.block();
    const int cycle = block.cycleBars();
    if (bar >= cycle) bar = 0;

    // titre et légende
    g.setColour (col::text);
    g.setFont (uiFont (16.0f, true));
    g.drawText ("Mesure", 20, 18, 80, 40, juce::Justification::centredLeft);

    auto legend = [&] (int x, juce::Colour c, bool dashed, const juce::String& t)
    {
        juce::Rectangle<float> sw ((float) x, 32, 14, 14);
        if (dashed) { g.setColour (col::dim); g.drawRect (sw, 1); }
        else { g.setColour (c); g.fillRoundedRectangle (sw, 3); }
        g.setColour (col::muted);
        g.setFont (uiFont (13.0f));
        g.drawText (t, x + 20, 26, 160, 26, juce::Justification::centredLeft);
    };
    const int lx = getWidth() - 560;
    legend (lx, col::amber, false, T ("Départ auto"));
    legend (lx + 130, col::blue, false, T ("Redémarrage ajouté"));
    legend (lx + 300, {}, true, T ("Silence"));

    auto ga = gridArea();
    g.setFont (monoFont (12.0f));
    for (int s = 0; s < 16; ++s)
    {
        auto c = cellRect (0, s);
        g.setColour (s % 4 == 0 ? col::text : col::muted);
        g.drawText (juce::String (s + 1), c.getX(), ga.getY(), c.getWidth(), 18, juce::Justification::centred);
    }
    g.setColour (col::muted);
    g.setFont (uiFont (12.0f));
    g.drawText ("Ligne", ga.getX(), ga.getY(), 100, 18, juce::Justification::centredLeft);
    g.drawText (T ("Aperçu du cycle"), ga.getRight() - overviewW + 12, ga.getY(), overviewW, 18, juce::Justification::centredLeft);

    const int playStep = ctx.engine.isPlaying() && ctx.engine.uiBlock.load() == ctx.project.editBlock ? ctx.engine.uiStep.load() : -1;

    for (int l = 0; l < kLines; ++l)
    {
        const auto& ls = block.lines[(size_t) l];
        const bool empty = ls.isEmpty();
        auto c0 = cellRect (l, 0);
        const float alpha = empty ? 0.4f : 1.0f;

        // étiquette
        g.setColour (col::muted.withMultipliedAlpha (alpha));
        g.setFont (monoFont (13.0f));
        g.drawText (juce::String (l + 1).paddedLeft ('0', 2), ga.getX(), c0.getY(), 26, c0.getHeight(), juce::Justification::centredLeft);
        juce::Rectangle<float> mb ((float) ga.getX() + 30, (float) c0.getCentreY() - 12, 26, 24);
        g.setColour (ls.mute ? col::amber : col::panel2);
        g.fillRoundedRectangle (mb, 5);
        g.setColour (ls.mute ? col::bg : col::text.withMultipliedAlpha (alpha));
        g.setFont (uiFont (11.0f, true));
        g.drawText ("M", mb, juce::Justification::centred);
        g.setColour (col::text.withMultipliedAlpha (alpha));
        g.setFont (uiFont (13.5f));
        const int tx = ga.getX() + 64;
        g.drawText (empty ? juce::String ("Vide") : ctx.library.dict.roleLabel (ls.role), tx, c0.getY(), labelW - 72, c0.getHeight() / 2 + 2,
                    juce::Justification::bottomLeft, true);
        g.setColour (col::muted.withMultipliedAlpha (alpha));
        g.setFont (uiFont (11.5f));
        g.drawText (empty ? juce::String (T ("—")) : (ls.srcBpm > 0 ? juce::String (ls.bars) + " mes" : T ("one-shot")) + T (" · ") + ls.name,
                    tx, c0.getCentreY() + 1, labelW - 72, c0.getHeight() / 2, juce::Justification::topLeft, true);

        // pas
        const int loopSteps = juce::jmax (1, ls.bars) * kStepsPerBar;
        for (int s = 0; s < 16; ++s)
        {
            const int gs = bar * 16 + s;
            auto r = cellRect (l, s).toFloat();
            const bool on = ! empty && ls.steps[(size_t) gs];
            if (on)
            {
                g.setColour (gs % loopSteps == 0 ? col::amber : col::blue);
                g.fillRoundedRectangle (r, 4);
            }
            else
            {
                g.setColour ((s / 4) % 2 == 0 ? col::cell : juce::Colour (0xff26262c));
                g.fillRoundedRectangle (r, 4);
                g.setColour (col::border.withMultipliedAlpha (alpha));
                g.drawRoundedRectangle (r.reduced (0.5f), 4, 1);
            }
            if (gs == playStep)
            {
                g.setColour (juce::Colours::white.withAlpha (on ? 0.45f : 0.12f));
                g.fillRoundedRectangle (r, 4);
            }
        }

        // aperçu du cycle (une case par mesure)
        auto ov = juce::Rectangle<int> (ga.getRight() - overviewW + 12, c0.getY(), overviewW - 12, c0.getHeight());
        const int n = cycle;
        const float bw = (ov.getWidth() - (n - 1) * 3) / (float) n;
        auto states = empty ? juce::Array<BarState>() : overview (ls, cycle);
        for (int b = 0; b < n; ++b)
        {
            juce::Rectangle<float> br (ov.getX() + b * (bw + 3), (float) ov.getCentreY() - 9, bw, 18);
            const auto st = empty ? BarState::Silence : states[b];
            if (st == BarState::Silence)
            {
                g.setColour (col::dim.withMultipliedAlpha (alpha));
                g.drawRoundedRectangle (br.reduced (0.5f), 3, 1);
            }
            else
            {
                g.setColour (st == BarState::Start ? col::amber : st == BarState::Restart ? col::blue : col::amberDk);
                g.fillRoundedRectangle (br, 3);
            }
            if (b == bar)
            {
                g.setColour (col::text.withAlpha (0.6f));
                g.drawRoundedRectangle (br.expanded (1.5f), 4, 1);
            }
        }
    }

    g.setColour (col::muted);
    g.setFont (uiFont (12.5f));
    g.drawFittedText (T ("Un pas allumé relance la loop depuis son début. Elle joue jusqu'au pas allumé suivant ou jusqu'à sa fin ; "
                         "sans relance, c'est un silence. Clic : allumer/éteindre, glisser pour peindre, clic droit sur une ligne : réinitialiser."),
                      20, getHeight() - 36, getWidth() - 40, 30, juce::Justification::centredLeft, 2);
}

void SequencerPage::resized()
{
    auto r = juce::Rectangle<int> (104, 18, 0, 40);
    for (int i = 0; i < kMaxBars; ++i) { barB[i].setBounds (r.getX() + i * 58, r.getY(), 52, 40); }
    refresh();
}

void SequencerPage::refresh()
{
    const int cycle = ctx.block().cycleBars();
    if (bar >= cycle) bar = 0;
    for (int i = 0; i < kMaxBars; ++i)
    {
        barB[i].setVisible (i < cycle);
        barB[i].setToggleState (i == bar, juce::dontSendNotification);
    }
    resetB.setBounds (juce::Rectangle<int> (104 + cycle * 58 + 16, 18, 150, 40));
    repaint();
}

void SequencerPage::tick()
{
    const int st = ctx.engine.isPlaying() ? ctx.engine.uiStep.load() : -1;
    if (st != lastStep) { lastStep = st; repaint (gridArea()); }
}

void SequencerPage::mouseDown (const juce::MouseEvent& e)
{
    auto ga = gridArea();
    // clic sur l'étiquette d'une ligne : mute ou menu
    for (int l = 0; l < kLines; ++l)
    {
        auto c0 = cellRect (l, 0);
        juce::Rectangle<int> label (ga.getX(), c0.getY(), labelW - 8, c0.getHeight());
        if (! label.contains (e.getPosition())) continue;
        auto& ls = ctx.block().lines[(size_t) l];
        if (ls.isEmpty()) return;
        ctx.selectedLine = l;
        if (e.mods.isPopupMenu())
        {
            juce::PopupMenu m;
            m.addItem (1, T ("Réinitialiser les départs de cette ligne"));
            m.addItem (2, T ("Effacer tous les pas de cette ligne"));
            m.addItem (3, T ("Recopier la mesure affichée sur tout le cycle"));
            m.showMenuAsync ({}, [this, l] (int r)
            {
                auto& line = ctx.block().lines[(size_t) l];
                const int cycle = ctx.block().cycleBars();
                if (r == 1) { line.stepsEdited = false; ctx.block().refreshAutoSteps(); }
                if (r == 2) { line.steps.fill (false); line.stepsEdited = true; line.patternBars = cycle; }
                if (r == 3)
                {
                    for (int b = 0; b < cycle; ++b)
                        for (int s = 0; s < 16; ++s)
                            line.steps[(size_t) (b * 16 + s)] = line.steps[(size_t) (bar * 16 + s)];
                    line.stepsEdited = true; line.patternBars = cycle;
                }
                if (r > 0) ctx.commit();
            });
        }
        else if (e.x < ga.getX() + 60)
        {
            ls.mute = ! ls.mute;
            ctx.commit();
        }
        else ctx.sendSynchronousChangeMessage();
        return;
    }

    // clic dans l'aperçu : choisir la mesure
    if (e.x > ga.getRight() - overviewW)
    {
        const int cycle = ctx.block().cycleBars();
        const float bw = (overviewW - 12) / (float) cycle;
        const int b = juce::jlimit (0, cycle - 1, (int) ((e.x - (ga.getRight() - overviewW + 12)) / bw));
        bar = b;
        refresh();
        return;
    }

    int l = 0, s = 0;
    if (! hitCell (e.getPosition(), l, s)) return;
    auto& ls = ctx.block().lines[(size_t) l];
    if (ls.isEmpty()) return;
    const int gs = bar * 16 + s;
    painting = true;
    paintLine = l;
    paintValue = ! ls.steps[(size_t) gs];
    ls.steps[(size_t) gs] = paintValue;
    ls.stepsEdited = true;
    ls.patternBars = ctx.block().cycleBars();
    ctx.selectedLine = l;
    ctx.commit();
}

void SequencerPage::mouseDrag (const juce::MouseEvent& e)
{
    if (! painting) return;
    int l = 0, s = 0;
    if (! hitCell (e.getPosition(), l, s) || l != paintLine) return;
    auto& ls = ctx.block().lines[(size_t) l];
    const int gs = bar * 16 + s;
    if (ls.steps[(size_t) gs] != paintValue)
    {
        ls.steps[(size_t) gs] = paintValue;
        ctx.commit();
    }
}

void SequencerPage::mouseUp (const juce::MouseEvent&) { painting = false; paintLine = -1; }
}
