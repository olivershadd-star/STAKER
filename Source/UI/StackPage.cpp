#include "StackPage.h"

namespace emp
{
// Mise en page commune (en-tête + lignes)
namespace cols
{
    constexpr int num = 36, len = 62, key = 64, pitch = 62, pan = 34, btn = 30, fx = 36, gap = 8;
}

// ======================================================================= LineRow
LineRow::LineRow (AppContext& c, int i) : ctx (c), index (i)
{
    vol.setSliderStyle (juce::Slider::LinearHorizontal);
    vol.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    vol.setRange (-60.0, 6.0, 0.1);
    vol.setSkewFactorFromMidPoint (-12.0);
    vol.setDoubleClickReturnValue (true, 0.0);
    vol.setPopupDisplayEnabled (true, false, nullptr);
    vol.textFromValueFunction = [] (double v) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; };
    vol.onValueChange = [this] { ls().volDb = (float) vol.getValue(); ctx.commit(); };
    addAndMakeVisible (vol);

    pitch.setSliderStyle (juce::Slider::LinearBar);
    pitch.setRange (-12, 12, 1);
    pitch.setDoubleClickReturnValue (true, 0.0);
    pitch.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    pitch.textFromValueFunction = [] (double v) { return v == 0 ? juce::String ("0") : (v > 0 ? "+" : "") + juce::String ((int) v); };
    pitch.setTooltip (T ("Pitch en demi-tons (glisser, double-clic = 0)"));
    pitch.onValueChange = [this] { ls().pitch = (int) pitch.getValue(); ctx.commit(); };
    addAndMakeVisible (pitch);

    pan.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    pan.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    pan.setRange (-1.0, 1.0, 0.01);
    pan.setDoubleClickReturnValue (true, 0.0);
    pan.setPopupDisplayEnabled (true, false, nullptr);
    pan.textFromValueFunction = [] (double v)
    {
        if (std::abs (v) < 0.01) return juce::String ("Centre");
        return (v < 0 ? "G " : "D ") + juce::String (juce::roundToInt (std::abs (v) * 100));
    };
    pan.onValueChange = [this] { ls().pan = (float) pan.getValue(); ctx.commit(); };
    addAndMakeVisible (pan);

    for (auto* b : { &muteB, &soloB, &swipeB, &clearB }) { styleButton (*b); addAndMakeVisible (b); }
    muteB.setColour (juce::TextButton::buttonOnColourId, col::amber);
    soloB.setColour (juce::TextButton::buttonOnColourId, col::blue);
    muteB.setTooltip ("Mute");
    soloB.setTooltip ("Solo");
    swipeB.setButtonText (juce::String::fromUTF8 ("\xe2\x87\x84"));
    swipeB.setTooltip (T ("Swipe : tirer une autre loop qui correspond à la demande"));
    clearB.setButtonText (juce::String::fromUTF8 ("\xc3\x97"));
    clearB.setTooltip (T ("Vider la ligne"));
    muteB.onClick = [this] { ls().mute = ! ls().mute; ctx.commit(); };
    soloB.onClick = [this] { ls().solo = ! ls().solo; ctx.commit(); };
    swipeB.onClick = [this]
    {
        if (ctx.gen.swipeLine (ctx.block(), index, ctx.project.bpm)) { ctx.selectedLine = index; ctx.commit(); }
        else ctx.say (T ("Pas d'autre loop trouvée pour cette ligne"));
    };
    clearB.onClick = [this] { ls().clear(); ctx.block().refreshAutoSteps(); ctx.commit(); };
}

LineState& LineRow::ls() { return ctx.block().lines[(size_t) index]; }

void LineRow::refresh()
{
    auto& l = ls();
    const bool empty = l.isEmpty();
    for (juce::Component* c : { (juce::Component*) &vol, (juce::Component*) &pitch, (juce::Component*) &pan,
                                (juce::Component*) &muteB, (juce::Component*) &soloB, (juce::Component*) &swipeB, (juce::Component*) &clearB })
        c->setVisible (! empty);
    if (! empty)
    {
        vol.setValue (l.volDb, juce::dontSendNotification);
        pitch.setValue (l.pitch, juce::dontSendNotification);
        pan.setValue (l.pan, juce::dontSendNotification);
        muteB.setToggleState (l.mute, juce::dontSendNotification);
        soloB.setToggleState (l.solo, juce::dontSendNotification);
    }
    repaint();
}

void LineRow::paint (juce::Graphics& g)
{
    auto& l = ls();
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool sel = ctx.selectedLine == index;

    if (l.isEmpty())
    {
        juce::Path p;
        p.addRoundedRectangle (r, 6);
        juce::Path dashed;
        const float dash[] = { 4.0f, 4.0f };
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, p, dash, 2);
        g.setColour (dragOver ? col::amber : (sel ? col::muted : col::border));
        g.fillPath (dashed);
        g.setColour (col::muted);
        g.setFont (monoFont (13.0f));
        g.drawText (juce::String (index + 1).paddedLeft ('0', 2), 10, 0, cols::num, getHeight(), juce::Justification::centredLeft);
        g.setFont (uiFont (13.0f));
        g.drawText (dragOver ? T ("Lâcher ici") : T ("Glisser une loop ici"), 10 + cols::num + cols::gap, 0, 300, getHeight(), juce::Justification::centredLeft);
        return;
    }

    g.setColour (sel ? col::panel2 : col::panel);
    g.fillRoundedRectangle (r, 6);
    g.setColour (dragOver ? col::blue : (sel ? col::amber : juce::Colour (0xff26262c)));
    g.drawRoundedRectangle (r, 6, sel || dragOver ? 1.4f : 1.0f);

    int x = 10;
    g.setColour (col::muted);
    g.setFont (monoFont (13.0f));
    g.drawText (juce::String (index + 1).paddedLeft ('0', 2), x, 0, cols::num, getHeight(), juce::Justification::centredLeft);
    // petit vu-mètre
    if (level > 0.001f)
    {
        g.setColour (col::amber.withAlpha (juce::jlimit (0.2f, 1.0f, level)));
        g.fillRoundedRectangle ((float) x + 22, (float) getHeight() * 0.5f - 3, 6, 6, 3);
    }
    x += cols::num + cols::gap;

    const int nameW = vol.getX() - x - cols::len - cols::key - 3 * cols::gap;
    g.setColour (l.mute ? col::dim : col::text);
    g.setFont (uiFont (14.0f));
    const int mid = getHeight() / 2;
    g.drawText (l.name, x, mid - 17, nameW, 17, juce::Justification::bottomLeft, true);
    g.setColour (col::muted);
    g.setFont (uiFont (11.5f));
    g.drawText (ctx.library.dict.roleLabel (l.role) + (l.pack.isNotEmpty() ? T (" · ") + l.pack : juce::String()),
                x, mid + 1, nameW, 15, juce::Justification::topLeft, true);
    x += nameW + cols::gap;

    g.setColour (col::text);
    g.setFont (monoFont (13.0f));
    g.drawText (l.srcBpm > 0 ? juce::String (l.bars) + " mes" : T ("shot"), x, 0, cols::len, getHeight(), juce::Justification::centredLeft);
    x += cols::len + cols::gap;
    juce::String key = keyName (l.keySemitone, l.keyMinor);
    if (l.keySemitone >= 0 && l.pitch != 0) key = keyName ((l.keySemitone + l.pitch % 12 + 12) % 12, l.keyMinor);
    g.drawText (key, x, 0, cols::key, getHeight(), juce::Justification::centredLeft);

    // nombre d'effets actifs
    const int n = l.activeFxCount();
    juce::Rectangle<float> fb ((float) getWidth() - 8 - cols::fx, (float) getHeight() * 0.5f - 14, (float) cols::fx, 28);
    g.setColour (n > 0 ? col::amberBg : col::cell);
    g.fillRoundedRectangle (fb, 5);
    g.setColour (n > 0 ? col::amber : col::muted);
    g.setFont (monoFont (12.0f));
    g.drawText (juce::String (n) + "/4", fb, juce::Justification::centred);
}

void LineRow::resized()
{
    auto r = getLocalBounds().reduced (8, 0);
    r.removeFromRight (cols::fx + cols::gap);
    const int bh = 28, by = (getHeight() - bh) / 2;
    auto place = [&] (juce::Component& c, int w) { c.setBounds (r.removeFromRight (w).withY (by).withHeight (bh)); r.removeFromRight (4); };
    place (clearB, cols::btn);
    place (swipeB, cols::btn);
    place (soloB, cols::btn);
    place (muteB, cols::btn);
    r.removeFromRight (cols::gap - 4);
    pan.setBounds (r.removeFromRight (cols::pan).withSizeKeepingCentre (cols::pan, 30));
    r.removeFromRight (cols::gap);
    pitch.setBounds (r.removeFromRight (cols::pitch).withSizeKeepingCentre (cols::pitch, 26));
    r.removeFromRight (cols::gap);
    const int vw = juce::jlimit (90, 220, r.getWidth() / 4);
    vol.setBounds (r.removeFromRight (vw).withSizeKeepingCentre (vw, 24));
}

void LineRow::mouseDown (const juce::MouseEvent& e)
{
    ctx.selectedLine = index;
    if (e.mods.isPopupMenu() && ! ls().isEmpty())
    {
        juce::PopupMenu m;
        m.addItem (1, T ("Swipe (autre loop)"));
        m.addItem (2, T ("Réinitialiser son séquençage"));
        m.addItem (3, T ("Remettre volume, pitch et pan à zéro"));
        m.addItem (4, T ("Vider la ligne"));
        m.addSeparator();
        juce::PopupMenu sm;
        sm.addItem (10, T ("Auto (Beats pour les percussions)"), true, ls().stretchMode == 0);
        sm.addItem (11, T ("Beats : découpe en 1/16, attaques nettes"), true, ls().stretchMode == 1);
        sm.addItem (12, T ("Texture : time-stretch, pour les sons tenus"), true, ls().stretchMode == 2);
        m.addSubMenu (T ("Mise au tempo"), sm);
        m.showMenuAsync ({}, [this] (int r)
        {
            if (r == 1) swipeB.triggerClick();
            if (r == 2) { ls().stepsEdited = false; ctx.block().refreshAutoSteps(); ctx.commit(); }
            if (r == 3) { ls().volDb = 0; ls().pitch = 0; ls().pan = 0; ctx.commit(); }
            if (r == 4) clearB.triggerClick();
            if (r >= 10 && r <= 12) { ls().stretchMode = r - 10; ctx.commit(); }
        });
    }
    ctx.sendSynchronousChangeMessage();
}

bool LineRow::isInterestedInDragSource (const SourceDetails& d)
{
    return d.description.toString().startsWith ("loop:");
}

void LineRow::itemDropped (const SourceDetails& d)
{
    dragOver = false;
    LoopInfo l;
    if (ctx.library.findByPath (d.description.toString().substring (5), l))
        ctx.putLoop (l, index);
    repaint();
}

// ======================================================================= StackView
StackView::StackView (AppContext& c) : ctx (c)
{
    for (int i = 0; i < kLines; ++i) addAndMakeVisible (rows.add (new LineRow (c, i)));
}

void StackView::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    if (rows.isEmpty()) return;
    auto* r0 = rows[0];
    g.setColour (col::muted);
    g.setFont (uiFont (12.0f));
    const int y = r0->getY() - 22;
    const int x0 = r0->getX() + 10;
    g.drawText ("#", x0, y, 30, 18, juce::Justification::centredLeft);
    g.drawText ("Loop", x0 + cols::num + cols::gap, y, 100, 18, juce::Justification::centredLeft);
    // repères alignés sur une ligne remplie
    int vx = 0;
    for (auto* c : r0->getChildren())
        if (auto* s = dynamic_cast<juce::Slider*> (c))
        {
            const auto b = s->getBounds() + r0->getPosition();
            if (s->getSliderStyle() == juce::Slider::LinearHorizontal) { g.drawText ("Volume", b.getX(), y, 80, 18, juce::Justification::centredLeft); vx = b.getX(); }
            else if (s->getSliderStyle() == juce::Slider::LinearBar) g.drawText ("Pitch", b.getX(), y, 60, 18, juce::Justification::centredLeft);
            else g.drawText ("Pan", b.getX(), y, 40, 18, juce::Justification::centredLeft);
        }
    if (vx > 0)
    {
        g.drawText ("Ton.", vx - cols::gap - cols::key, y, 50, 18, juce::Justification::centredLeft);
        g.drawText ("Long.", vx - 2 * cols::gap - cols::key - cols::len, y, 50, 18, juce::Justification::centredLeft);
    }
    g.drawText ("Ligne", r0->getRight() - 8 - cols::fx - cols::gap - 4 * (cols::btn + 4), y, 60, 18, juce::Justification::centredLeft);
    g.setColour (col::amber);
    g.drawText (T ("Bloc ") + blockLetter (ctx.project.editBlock) + T (" · cycle ") + juce::String (ctx.block().cycleBars()) + " mes.",
                r0->getRight() - 220, 4, 220, 18, juce::Justification::centredRight);
}

void StackView::resized()
{
    auto r = getLocalBounds().reduced (16, 0);
    r.removeFromTop (34);
    r.removeFromBottom (8);
    const int h = juce::jlimit (30, 46, r.getHeight() / kLines);
    for (auto* row : rows) row->setBounds (r.removeFromTop (h).reduced (0, 2));
}

void StackView::refresh()
{
    for (auto* r : rows) r->refresh();
    repaint();
}

void StackView::updateLevels()
{
    for (int i = 0; i < kLines; ++i)
    {
        const float v = ctx.engine.uiLevel[i].exchange (0.0f);
        auto* r = rows[i];
        const float nl = juce::jmax (v, r->level * 0.8f);
        if (std::abs (nl - r->level) > 0.01f || (r->level > 0 && nl < 0.01f))
        {
            r->level = nl < 0.01f ? 0 : nl;
            r->repaint (0, 0, 50, r->getHeight());
        }
    }
}

// ======================================================================= FxPanel
static constexpr int kCellW = 74, kCellH = 78, kSlotHead = 40;

FxSlot& FxPanel::slotData (int i) { return ctx.line().fx[(size_t) i]; }
const FxType* FxPanel::typeOf (int i) { return findFxType (slotData (i).type); }

// ---- un réglage
FxPanel::Cell::Cell (FxPanel& o, int s, int p) : owner (o), slot (s), param (p)
{
    const auto* t = owner.typeOf (slot);
    const auto& fp = t->params[(size_t) param];
    name = fp.name;
    kind = fp.kind;
    if (kind == FxParam::Choice)
    {
        for (int i = 0; i < fp.choices.size(); ++i) choice.addItem (fp.choices[i], i + 1);
        choice.onChange = [this]
        {
            auto& d = owner.slotData (slot);
            const int n = juce::jmax (2, choice.getNumItems());
            if (param < (int) d.values.size())
                d.values[(size_t) param] = (float) (choice.getSelectedId() - 1) / (float) (n - 1);
            owner.ctx.commit();
        };
        addAndMakeVisible (choice);
    }
    else if (kind == FxParam::Toggle)
    {
        toggle.onClick = [this]
        {
            auto& d = owner.slotData (slot);
            if (param < (int) d.values.size()) d.values[(size_t) param] = toggle.getToggleState() ? 1.0f : 0.0f;
            owner.ctx.commit();
        };
        addAndMakeVisible (toggle);
    }
    else
    {
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        knob.setRange (0.0, 1.0, 0.0);
        knob.setDoubleClickReturnValue (true, fp.def);
        knob.setPopupDisplayEnabled (true, true, nullptr);
        knob.textFromValueFunction = [this] (double v)
        {
            if (auto* tt = owner.typeOf (slot)) return fxParamText (*tt, param, (float) v);
            return juce::String();
        };
        knob.onValueChange = [this]
        {
            auto& d = owner.slotData (slot);
            if (param < (int) d.values.size()) d.values[(size_t) param] = (float) knob.getValue();
            owner.ctx.commit();
        };
        addAndMakeVisible (knob);
    }
}

void FxPanel::Cell::refresh()
{
    const auto& d = owner.slotData (slot);
    const float v = param < (int) d.values.size() ? d.values[(size_t) param] : 0.0f;
    if (kind == FxParam::Choice)
        choice.setSelectedId (1 + juce::roundToInt (v * (float) juce::jmax (1, choice.getNumItems() - 1)), juce::dontSendNotification);
    else if (kind == FxParam::Toggle)
        toggle.setToggleState (v > 0.5f, juce::dontSendNotification);
    else
        knob.setValue (v, juce::dontSendNotification);
    setAlpha (d.on ? 1.0f : 0.45f);
    repaint();
}

void FxPanel::Cell::resized()
{
    auto r = getLocalBounds().reduced (2);
    r.removeFromTop (14);
    r.removeFromBottom (14);
    if (kind == FxParam::Choice) choice.setBounds (r.withSizeKeepingCentre (r.getWidth(), 24));
    else if (kind == FxParam::Toggle) toggle.setBounds (r.withSizeKeepingCentre (26, 26));
    else knob.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()), juce::jmin (r.getWidth(), r.getHeight())));
}

void FxPanel::Cell::paint (juce::Graphics& g)
{
    g.setColour (col::muted);
    g.setFont (uiFont (10.5f));
    g.drawFittedText (name, 1, 0, getWidth() - 2, 14, juce::Justification::centred, 1, 0.8f);
    if (kind == FxParam::Knob)
    {
        const auto& d = owner.slotData (slot);
        if (auto* t = owner.typeOf (slot))
        {
            g.setColour (col::text);
            g.drawFittedText (fxParamText (*t, param, param < (int) d.values.size() ? d.values[(size_t) param] : 0.0f),
                              1, getHeight() - 14, getWidth() - 2, 14, juce::Justification::centred, 1, 0.7f);
        }
    }
}

// ---- un emplacement
FxPanel::Slot::Slot (FxPanel& o, int i) : owner (o), index (i)
{
    type.addItem (T ("— Aucun —"), 1);
    juce::String group;
    const auto& types = fxTypes();
    for (size_t k = 0; k < types.size(); ++k)
    {
        if (types[k].group != group) { group = types[k].group; type.addSectionHeading (group); }
        type.addItem (types[k].label, (int) k + 2);
    }
    type.onChange = [this]
    {
        auto& slot = owner.slotData (index);
        const int sel = type.getSelectedId();
        const auto newId = sel <= 1 ? juce::String() : fxTypes()[(size_t) (sel - 2)].id;
        if (newId != slot.type) setSlotType (slot, newId);
        owner.ctx.commit();
    };
    addAndMakeVisible (type);

    on.setTooltip (T ("Activer / contourner l'effet"));
    on.onClick = [this]
    {
        owner.slotData (index).on = on.getToggleState();
        owner.ctx.commit();
    };
    addAndMakeVisible (on);
}

int FxPanel::Slot::preferredHeight (int width) const
{
    const int perRow = juce::jmax (1, (width - 16) / kCellW);
    const int rows = (cells.size() + perRow - 1) / perRow;
    return kSlotHead + rows * kCellH + (rows > 0 ? 8 : 0);
}

void FxPanel::Slot::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (col::cell);
    g.fillRoundedRectangle (r, 8);
    g.setColour (juce::Colour (0xff2a2a30));
    g.drawRoundedRectangle (r, 8, 1);
    g.setColour (col::muted);
    g.setFont (monoFont (12.0f));
    g.drawText (juce::String (index + 1), 8, 6, 16, 28, juce::Justification::centredLeft);
}

void FxPanel::Slot::resized()
{
    auto r = getLocalBounds().reduced (8, 6);
    auto top = r.removeFromTop (28);
    top.removeFromLeft (16);
    on.setBounds (top.removeFromRight (28));
    top.removeFromRight (4);
    type.setBounds (top);
    r.removeFromTop (6);
    const int perRow = juce::jmax (1, r.getWidth() / kCellW);
    const int cw = r.getWidth() / perRow;
    for (int i = 0; i < cells.size(); ++i)
        cells[i]->setBounds (r.getX() + (i % perRow) * cw, r.getY() + (i / perRow) * kCellH, cw, kCellH);
}

void FxPanel::Slot::refresh()
{
    auto& slot = owner.slotData (index);
    if (slot.type != builtType)
    {
        cells.clear();
        if (auto* t = findFxType (slot.type))
            for (int i = 0; i < (int) t->params.size(); ++i)
                addAndMakeVisible (cells.add (new Cell (owner, index, i)));
        builtType = slot.type;
        int id = 1;
        const auto& types = fxTypes();
        for (size_t k = 0; k < types.size(); ++k) if (types[k].id == slot.type) id = (int) k + 2;
        type.setSelectedId (id, juce::dontSendNotification);
        resized();
    }
    type.setEnabled (! owner.ctx.line().isEmpty());
    on.setVisible (slot.type.isNotEmpty());
    on.setToggleState (slot.on, juce::dontSendNotification);
    for (auto* c : cells) c->refresh();
    repaint();
}

FxPanel::FxPanel (AppContext& c) : ctx (c)
{
    view.setViewedComponent (&content, false);
    view.setScrollBarsShown (true, false);
    view.setScrollBarThickness (8);
    addAndMakeVisible (view);
    for (int i = 0; i < kFxSlots; ++i) content.addAndMakeVisible (slots.add (new Slot (*this, i)));
}

void FxPanel::paint (juce::Graphics& g)
{
    g.fillAll (col::side);
    g.setColour (col::border);
    g.fillRect (0, 0, 1, getHeight());
    g.setColour (col::text);
    g.setFont (uiFont (15.0f, true));
    g.drawText ("Effets", 14, 10, 100, 22, juce::Justification::centredLeft);
    const auto& l = ctx.line();
    g.setColour (col::amber);
    g.setFont (uiFont (14.0f));
    g.drawText (T ("Ligne ") + juce::String (ctx.selectedLine + 1).paddedLeft ('0', 2)
                    + (l.isEmpty() ? T (" · vide") : T (" · ") + ctx.library.dict.roleLabel (l.role)),
                90, 10, getWidth() - 104, 22, juce::Justification::centredRight);
    g.setColour (col::muted);
    g.setFont (uiFont (11.5f));
    g.drawFittedText (T ("Suite ANKS FX, Fragment et effets Stacker. Double-clic sur un potard : valeur par défaut."),
                      14, getHeight() - 34, getWidth() - 28, 30, juce::Justification::topLeft, 2);
}

void FxPanel::layoutContent()
{
    const int w = view.getWidth() - view.getScrollBarThickness() - 2;
    int y = 0;
    for (auto* s : slots)
    {
        const int h = s->preferredHeight (w);
        s->setBounds (0, y, w, h);
        y += h + 8;
    }
    content.setSize (w, juce::jmax (y, 10));
}

void FxPanel::resized()
{
    view.setBounds (getLocalBounds().reduced (10, 0).withTrimmedTop (40).withTrimmedBottom (40));
    layoutContent();
}

void FxPanel::refresh()
{
    for (auto* s : slots) s->refresh();
    layoutContent();
    repaint();
}

// ======================================================================= CommandBar
CommandBar::CommandBar (AppContext& c) : ctx (c)
{
    input.setFont (uiFont (15.0f));
    input.setTextToShowWhenEmpty (T ("Fais-moi un stack électro-indus à 128, kick dur, basse roulante…"), col::dim);
    input.onReturnKey = [this] { run (input.getText()); };
    addAndMakeVisible (input);

    micB.setButtonText (T ("Dictée"));
    styleButton (micB);
    micB.setTooltip (T ("Commande vocale : clique ici puis appuie sur Windows + H (dictée Windows) et parle"));
    micB.onClick = [this]
    {
        input.grabKeyboardFocus();
        ctx.say (T ("Dictée : appuie sur Windows + H, parle, puis Entrée."));
    };
    addAndMakeVisible (micB);

    goB.setButtonText (T ("Générer le stack"));
    styleButton (goB, "primary");
    goB.onClick = [this] { run (input.getText()); };
    addAndMakeVisible (goB);

    for (auto* t : { "Change la basse", "Swipe tout", "Ajoute une nappe", "Garde kick et basse" })
    {
        auto* b = chips.add (new juce::TextButton (T (t)));
        styleButton (*b);
        b->onClick = [this, b] { run (b->getButtonText()); };
        addAndMakeVisible (b);
    }
}

void CommandBar::run (const juce::String& text)
{
    if (text.trim().isEmpty()) return;
    auto r = ctx.gen.run (text, ctx.block(), ctx.project.bpm, ctx.selectedLine);
    if (r.bpm > 0) ctx.project.bpm = r.bpm;
    if (r.changed || r.bpm > 0) ctx.commit();
    ctx.say (r.message);
}

void CommandBar::paint (juce::Graphics& g)
{
    g.fillAll (col::panel);
    g.setColour (col::border);
    g.fillRect (0, 0, getWidth(), 1);
    g.setColour (col::muted);
    g.setFont (uiFont (12.0f));
    g.drawText ("Commande", 20, 6, 200, 16, juce::Justification::centredLeft);
    g.setColour (col::blueLt);
    g.drawText (ctx.status, input.getX(), getHeight() - 20, getWidth() - 40, 16, juce::Justification::centredLeft, true);
}

void CommandBar::resized()
{
    auto r = getLocalBounds().reduced (20, 0);
    r.removeFromTop (24);
    r.removeFromBottom (22);
    int chipsW = 0;
    for (auto* b : chips) chipsW += juce::GlyphArrangement::getStringWidthInt (uiFont (13.0f), b->getButtonText()) + 34;
    auto chipsArea = r.removeFromRight (juce::jmin (chipsW, r.getWidth() / 2));
    for (auto* b : chips)
    {
        const int w = juce::GlyphArrangement::getStringWidthInt (uiFont (13.0f), b->getButtonText()) + 28;
        b->setBounds (chipsArea.removeFromLeft (w).withSizeKeepingCentre (w, 34));
        chipsArea.removeFromLeft (6);
        b->setVisible (b->getRight() <= getWidth() - 10);
    }
    r.removeFromRight (12);
    goB.setBounds (r.removeFromRight (160));
    r.removeFromRight (8);
    micB.setBounds (r.removeFromRight (72));
    r.removeFromRight (8);
    input.setBounds (r);
}
}
