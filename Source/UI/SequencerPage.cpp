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
    addAndMakeVisible (jbar);
}

juce::Rectangle<int> SequencerPage::gridArea() const
{
    return getLocalBounds().reduced (20, 0).withTrimmedTop (92).withTrimmedBottom (150);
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
            if (l.steps[(size_t) s].on)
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
    const int lx = getWidth() - 520;
    legend (lx, col::amber, false, T ("Départ auto"));
    legend (lx + 130, col::blue, false, T ("Redémarrage ajouté"));
    legend (lx + 300, {}, true, T ("Silence"));
    legend (lx - 290, juce::Colour (0xffc86bd6), false, T ("Platine B"));
    legend (lx - 160, juce::Colour (0xff4fc3a1), false, T ("Départ déplacé"));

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
            const auto& sd = ls.steps[(size_t) gs];
            const bool on = ! empty && sd.on;
            if (on)
            {
                juce::Colour c = gs % loopSteps == 0 ? col::amber : col::blue;
                if (sd.src == StepData::DeckB) c = juce::Colour (0xffc86bd6);
                else if (sd.src == StepData::Exact || ls.deckA16 != 0) c = juce::Colour (0xff4fc3a1);
                g.setColour (c);
                g.fillRoundedRectangle (r, 4);
                g.setColour (col::bg);
                g.setFont (uiFont (10.5f, true));
                static const char* mv[] = { "", "St", "Sc", "Bk", "D", "R" };
                juce::String mark = sd.reverse ? juce::String::fromUTF8 ("\xe2\x97\x80") : juce::String();
                if (sd.move > 0 && sd.move < StepData::NumMoves) mark << mv[sd.move];
                if (mark.isNotEmpty()) g.drawFittedText (mark, r.toNearestInt(), juce::Justification::centred, 1, 0.6f);
            }
            else
            {
                g.setColour ((s / 4) % 2 == 0 ? col::cell : juce::Colour (0xff26262c));
                g.fillRoundedRectangle (r, 4);
                g.setColour (col::border.withMultipliedAlpha (alpha));
                g.drawRoundedRectangle (r.reduced (0.5f), 4, 1);
            }
            if (l == selLine && gs == selStep)
            {
                g.setColour (col::text);
                g.drawRoundedRectangle (r.expanded (1.5f), 5, 1.6f);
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
    g.drawFittedText (T ("Un pas allumé relance la loop (platine A = son début). Clic : allumer/éteindre et choisir le pas, glisser pour peindre ; "
                         "clic droit sur un pas : le choisir pour le beat juggling (platine, sens, mouvement) dans la barre ci-dessus."),
                      20, getHeight() - 36, getWidth() - 40, 30, juce::Justification::centredLeft, 2);
}

void SequencerPage::resized()
{
    jbar.setBounds (getLocalBounds().reduced (20, 0).withTop (gridArea().getBottom() + 8).withHeight (96));
    auto r = juce::Rectangle<int> (104, 18, 0, 40);
    for (int i = 0; i < kMaxBars; ++i) { barB[i].setBounds (r.getX() + i * 58, r.getY(), 52, 40); }
    refresh();
}

void SequencerPage::refresh()
{
    jbar.refresh();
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
                if (r == 2) { line.steps.fill (StepData()); line.stepsEdited = true; line.patternBars = cycle; }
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
    ctx.selectedLine = l;
    if (e.mods.isPopupMenu())
    {
        // clic droit : choisir le pas pour le beat juggling (l'allume s'il est éteint)
        if (! ls.steps[(size_t) gs].on)
        {
            ls.steps[(size_t) gs].on = true;
            ls.stepsEdited = true;
            ls.patternBars = ctx.block().cycleBars();
        }
        select (l, gs);
        ctx.commit();
        return;
    }
    painting = true;
    paintLine = l;
    paintValue = ! ls.steps[(size_t) gs].on;
    ls.steps[(size_t) gs].on = paintValue;
    if (! paintValue) ls.steps[(size_t) gs] = StepData();
    ls.stepsEdited = true;
    ls.patternBars = ctx.block().cycleBars();
    if (paintValue) select (l, gs);
    else if (selLine == l && selStep == gs) select (-1, -1);
    ctx.commit();
}

void SequencerPage::mouseDrag (const juce::MouseEvent& e)
{
    if (! painting) return;
    int l = 0, s = 0;
    if (! hitCell (e.getPosition(), l, s) || l != paintLine) return;
    auto& ls = ctx.block().lines[(size_t) l];
    const int gs = bar * 16 + s;
    if (ls.steps[(size_t) gs].on != paintValue)
    {
        ls.steps[(size_t) gs].on = paintValue;
        if (! paintValue) ls.steps[(size_t) gs] = StepData();
        ctx.commit();
    }
}

void SequencerPage::mouseUp (const juce::MouseEvent&) { painting = false; paintLine = -1; }

// ======================================================================= beat juggling
static juce::String pos16Text (int s)
{
    return juce::String (s / 16 + 1) + "." + juce::String ((s % 16) / 4 + 1) + "." + juce::String (s % 4 + 1);
}

void SequencerPage::select (int line, int globalStep)
{
    selLine = line;
    selStep = globalStep;
    jbar.refresh();
    repaint();
}

StepData* SequencerPage::selected()
{
    if (selLine < 0 || selStep < 0) return nullptr;
    auto& ls = ctx.block().lines[(size_t) selLine];
    if (ls.isEmpty() || ! ls.steps[(size_t) selStep].on) return nullptr;
    return &ls.steps[(size_t) selStep];
}

void SequencerPage::edited()
{
    if (selLine < 0) return;
    auto& ls = ctx.block().lines[(size_t) selLine];
    ls.stepsEdited = true;
    ls.patternBars = ctx.block().cycleBars();
    ctx.commit();
}

SequencerPage::JuggleBar::JuggleBar (SequencerPage& o) : owner (o)
{
    src.addItem ("Platine A", 1);
    src.addItem ("Platine B", 2);
    src.addItem (T ("Position précise"), 3);
    src.onChange = [this] { if (auto* s = owner.selected()) { s->src = (juce::uint8) (src.getSelectedId() - 1); owner.edited(); } };

    move.addItem (T ("Aucun mouvement"), 1);
    for (auto* m : { "Stop", "Scratch", "Backspin", "Démarrage", "Roll" }) move.addItem (T (m), move.getNumItems() + 1);
    move.onChange = [this] { if (auto* s = owner.selected()) { s->move = (juce::uint8) (move.getSelectedId() - 1); owner.edited(); } };

    rev.onClick = [this] { if (auto* s = owner.selected()) { s->reverse = rev.getToggleState(); owner.edited(); } };

    auto setupBar = [] (juce::Slider& sl)
    {
        sl.setSliderStyle (juce::Slider::LinearBar);
        sl.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    };
    setupBar (pos);
    pos.textFromValueFunction = [] (double v) { return pos16Text ((int) v); };
    pos.onValueChange = [this] { if (auto* s = owner.selected()) { s->pos16 = (juce::int16) pos.getValue(); owner.edited(); } };

    setupBar (amount);
    amount.setRange (0.0, 1.0, 0.01);
    amount.textFromValueFunction = [this] (double v)
    {
        const int m = move.getSelectedId() - 1;
        if (m == StepData::Scratch) return juce::String (1.0 + 3.0 * v, 1) + "/temps";
        if (m == StepData::Backspin) return juce::String (juce::roundToInt (v * 100)) + " %";
        if (m == StepData::Roll) { static const int t[] = { 2, 3, 4, 6, 8, 12, 16 }; return "x" + juce::String (t[juce::jlimit (0, 6, (int) std::round (v * 6.0))]); }
        return v < 0.33 ? T ("douce") : (v < 0.66 ? T ("moyenne") : T ("sèche"));
    };
    amount.onValueChange = [this] { if (auto* s = owner.selected()) { s->amount = (float) amount.getValue(); owner.edited(); } };

    for (auto* d : { &deckA, &deckB })
    {
        setupBar (*d);
        d->textFromValueFunction = [] (double v) { return pos16Text ((int) v); };
    }
    deckA.onValueChange = [this]
    {
        if (owner.selLine < 0) return;
        owner.ctx.block().lines[(size_t) owner.selLine].deckA16 = (int) deckA.getValue();
        owner.ctx.commit();
    };
    deckB.onValueChange = [this]
    {
        if (owner.selLine < 0) return;
        owner.ctx.block().lines[(size_t) owner.selLine].deckB16 = (int) deckB.getValue();
        owner.ctx.commit();
    };

    for (juce::Component* c : { (juce::Component*) &src, (juce::Component*) &pos, (juce::Component*) &rev, (juce::Component*) &move,
                                (juce::Component*) &amount, (juce::Component*) &deckA, (juce::Component*) &deckB })
        addAndMakeVisible (c);
}

void SequencerPage::JuggleBar::refresh()
{
    auto* s = owner.selected();
    const bool lineOk = owner.selLine >= 0 && ! owner.ctx.block().lines[(size_t) owner.selLine].isEmpty();
    for (juce::Component* c : { (juce::Component*) &src, (juce::Component*) &rev, (juce::Component*) &move })
        c->setEnabled (s != nullptr);
    deckA.setEnabled (lineOk);
    deckB.setEnabled (lineOk);
    if (lineOk)
    {
        const auto& ls = owner.ctx.block().lines[(size_t) owner.selLine];
        const int loopSteps = juce::jmax (1, ls.bars) * kStepsPerBar;
        for (auto* sl : { &pos, &deckA, &deckB }) sl->setRange (0, loopSteps - 1, 1);
        deckA.setValue (ls.deckStart16 (0), juce::dontSendNotification);
        deckB.setValue (ls.deckStart16 (1), juce::dontSendNotification);
    }
    if (s != nullptr)
    {
        src.setSelectedId (s->src + 1, juce::dontSendNotification);
        move.setSelectedId (s->move + 1, juce::dontSendNotification);
        rev.setToggleState (s->reverse, juce::dontSendNotification);
        pos.setValue (s->pos16, juce::dontSendNotification);
        amount.setValue (s->amount, juce::dontSendNotification);
    }
    pos.setEnabled (s != nullptr && s->src == StepData::Exact);
    amount.setEnabled (s != nullptr && s->move != StepData::None);
    repaint();
}

void SequencerPage::JuggleBar::paint (juce::Graphics& g)
{
    g.setColour (col::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8);
    g.setColour (col::border);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 8, 1);
    g.setColour (col::text);
    g.setFont (uiFont (14.0f, true));
    juce::String title = "Beat juggling";
    if (owner.selLine >= 0 && owner.selStep >= 0)
        title << T (" · ligne ") << juce::String (owner.selLine + 1).paddedLeft ('0', 2) << T (" · pas ") << pos16Text (owner.selStep);
    else
        title << T (" · clic droit sur un pas pour le régler");
    g.drawText (title, 14, 6, getWidth() - 28, 20, juce::Justification::centredLeft);
    g.setColour (col::muted);
    g.setFont (uiFont (11.5f));
    for (auto& [c, t] : std::initializer_list<std::pair<juce::Component*, const char*>> {
             { &src, "Départ" }, { &pos, "Position" }, { &rev, "Sens" }, { &move, "Mouvement" },
             { &amount, "Réglage" }, { &deckA, "Platine A (ligne)" }, { &deckB, "Platine B (ligne)" } })
        g.drawText (T (t), c->getX(), c->getY() - 18, c->getWidth() + 40, 16, juce::Justification::centredLeft);
}

void SequencerPage::JuggleBar::resized()
{
    auto r = getLocalBounds().reduced (14, 0);
    r.removeFromTop (50);
    r = r.removeFromTop (32);
    auto place = [&r] (juce::Component& c, int w) { c.setBounds (r.removeFromLeft (w)); r.removeFromLeft (14); };
    place (src, 160);
    place (pos, 90);
    place (rev, 90);
    place (move, 170);
    place (amount, 110);
    r.removeFromLeft (30);
    place (deckA, 120);
    place (deckB, 120);
}
}
