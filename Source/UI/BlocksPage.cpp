#include "BlocksPage.h"

namespace emp
{
static constexpr int kPad = 104;

BlocksPage::BlocksPage (AppContext& c) : ctx (c)
{
    captureB.setButtonText (juce::String::fromUTF8 ("\xe2\x97\x8f  ") + "Capture");
    styleButton (captureB, "rec");
    captureB.setTooltip (T ("Inscrit sur la grille la dernière suite jouée aux pads"));
    captureB.onClick = [this] { capture(); };
    addAndMakeVisible (captureB);

    songB.setButtonText (juce::String::fromUTF8 ("\xe2\x96\xb6  ") + T ("Jouer le morceau"));
    styleButton (songB, "primary");
    songB.onClick = [this]
    {
        ctx.engine.play (Engine::Mode::Song);
        if (onTransportChanged) onTransportChanged();
    };
    addAndMakeVisible (songB);

    clearB.setButtonText (T ("Effacer la grille"));
    styleButton (clearB);
    clearB.onClick = [this]
    {
        for (auto& r : ctx.project.song) r.fill (-1);
        ctx.commit();
    };
    addAndMakeVisible (clearB);
}

juce::Rectangle<int> BlocksPage::padRect (int i) const
{
    return { 20 + i * (kPad + 12), 50, kPad, kPad };
}

juce::Rectangle<int> BlocksPage::gridArea() const
{
    return { 20, 270, getWidth() - 40, 4 * 52 + 60 };
}

juce::Rectangle<int> BlocksPage::cellRect (int row, int c) const
{
    auto g = gridArea();
    const int x0 = g.getX() + 74;
    const float cw = (g.getWidth() - 74) / (float) kSongCols;
    const int x = x0 + juce::roundToInt (c * cw), x2 = x0 + juce::roundToInt ((c + 1) * cw);
    return { x + 2, g.getY() + 24 + row * 52, x2 - x - 4, 46 };
}

void BlocksPage::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    g.setColour (col::text);
    g.setFont (uiFont (16.0f, true));
    g.drawText ("Pads", 20, 14, 200, 30, juce::Justification::centredLeft);

    const bool padsMode = ctx.engine.isPlaying() && ctx.engine.getMode() == Engine::Mode::Pads;
    const int playing = padsMode ? ctx.engine.uiBlock.load() : -1;
    const int queued = padsMode ? ctx.engine.uiQueued.load() : -1;

    for (int i = 0; i < kBlocks; ++i)
    {
        auto r = padRect (i).toFloat();
        const auto& b = ctx.project.blocks[(size_t) i];
        const bool empty = b.isEmpty();
        juce::Colour fill = col::panel2, txt = col::text;
        juce::String state = empty ? T ("vide") : T ("prêt");
        if (i == playing) { fill = col::amber; txt = col::bg; state = T ("en lecture"); }
        else if (i == queued) { fill = col::blueBg; state = T ("en attente"); }
        if (empty)
        {
            juce::Path p, d; p.addRoundedRectangle (r.reduced (0.5f), 10);
            const float dash[] = { 4, 4 };
            juce::PathStrokeType (1).createDashedStroke (d, p, dash, 2);
            g.setColour (col::border2); g.fillPath (d);
            txt = col::muted;
        }
        else
        {
            g.setColour (fill);
            g.fillRoundedRectangle (r, 10);
            g.setColour (i == queued ? col::blue : (i == playing ? col::amber : col::border2));
            g.drawRoundedRectangle (r.reduced (0.5f), 10, i == queued ? 2.0f : 1.0f);
        }
        if (i == ctx.brush && ! empty)
        {
            g.setColour (col::text.withAlpha (0.8f));
            g.fillEllipse (r.getRight() - 16, r.getY() + 8, 7, 7);
        }
        g.setColour (txt);
        g.setFont (uiFont (34.0f, true));
        g.drawText (blockLetter (i), r.reduced (12, 6).withHeight (44), juce::Justification::topLeft);
        g.setFont (uiFont (12.0f));
        g.drawFittedText ((empty ? juce::String() : juce::String (b.cycleBars()) + T (" mes · ")) + state,
                          r.reduced (12, 10).toNearestInt(), juce::Justification::bottomLeft, 2);
    }

    // état de lecture
    auto info = juce::Rectangle<int> (20, padRect (0).getBottom() + 10, getWidth() - 40, 40);
    g.setFont (uiFont (13.5f));
    g.setColour (col::muted);
    juce::String s;
    if (padsMode)
    {
        s << T ("En lecture : ") << blockLetter (playing);
        if (queued >= 0) s << T ("\nSuivant : ") << blockLetter (queued) << T (" — démarre à la fin de ") << blockLetter (playing);
    }
    else if (ctx.engine.isPlaying() && ctx.engine.getMode() == Engine::Mode::Song)
        s << T ("Morceau : colonne ") << (ctx.engine.uiSongCol.load() + 1);
    else
        s << T ("Clique un pad pour le lancer ; le suivant attend la fin du bloc en cours. Pinceau de la grille : ")
          << blockLetter (ctx.brush);
    g.drawFittedText (s, info, juce::Justification::topLeft, 2);

    // grille du morceau
    auto ga = gridArea();
    g.setColour (col::text);
    g.setFont (uiFont (16.0f, true));
    g.drawText (T ("Arrangement · 4 lignes × 32 pas"), ga.getX(), ga.getY() - 34, 400, 26, juce::Justification::centredLeft);
    g.setFont (monoFont (11.0f));
    for (int c = 0; c < kSongCols; ++c)
    {
        auto r = cellRect (0, c);
        g.setColour (col::muted);
        g.drawText (juce::String (c + 1), r.getX(), ga.getY(), r.getWidth(), 18, juce::Justification::centred);
    }
    const int playCol = ctx.engine.isPlaying() && ctx.engine.getMode() == Engine::Mode::Song ? ctx.engine.uiSongCol.load() : -1;
    for (int row = 0; row < kSongRows; ++row)
    {
        auto r0 = cellRect (row, 0);
        g.setColour (col::muted);
        g.setFont (uiFont (13.0f));
        g.drawText ("Ligne " + juce::String (row + 1), ga.getX(), r0.getY(), 70, r0.getHeight(), juce::Justification::centredLeft);
        for (int c = 0; c < kSongCols; ++c)
        {
            auto r = cellRect (row, c).toFloat();
            const int b = ctx.project.song[(size_t) row][(size_t) c];
            if (b >= 0)
            {
                g.setColour (blockColour (b).withAlpha (ctx.project.blocks[(size_t) b].isEmpty() ? 0.35f : 1.0f));
                g.fillRoundedRectangle (r, 4);
                g.setColour (col::bg);
                g.setFont (uiFont (14.0f, true));
                g.drawText (blockLetter (b), r, juce::Justification::centred);
            }
            else
            {
                g.setColour (col::side);
                g.fillRoundedRectangle (r, 4);
                g.setColour (juce::Colour (0xff26262c));
                g.drawRoundedRectangle (r.reduced (0.5f), 4, 1);
            }
            if (c == playCol)
            {
                g.setColour (juce::Colours::white.withAlpha (0.25f));
                g.fillRoundedRectangle (r, 4);
            }
        }
    }
    // durée des colonnes
    auto rd = cellRect (kSongRows, 0);
    g.setColour (col::muted);
    g.setFont (uiFont (12.0f));
    g.drawText (T ("Durée"), ga.getX(), rd.getY(), 70, 22, juce::Justification::centredLeft);
    for (int c = 0; c < kSongCols; ++c)
    {
        const int d = ctx.project.columnBars (c);
        if (d == 0) continue;
        auto r = cellRect (kSongRows, c).withHeight (22).toFloat();
        if (d < 4) { g.setColour (col::blueBg); g.fillRoundedRectangle (r, 3); }
        g.setColour (d < 4 ? col::blueLt : col::text);
        g.setFont (monoFont (12.0f));
        g.drawText (juce::String (d), r, juce::Justification::centred);
    }

    g.setColour (col::muted);
    g.setFont (uiFont (12.5f));
    g.drawFittedText (T ("Les blocs d'une même colonne jouent ensemble. Une colonne dure autant que son bloc le plus long ; "
                         "les colonnes de 1 ou 2 mesures (en bleu) sont les pivots et les breaks. "
                         "Clic : poser le bloc du pinceau (dernier pad cliqué) · clic droit : effacer."),
                      20, ga.getBottom() + 4, getWidth() - 40, 40, juce::Justification::topLeft, 2);
}

void BlocksPage::resized()
{
    const int x = padRect (kBlocks - 1).getRight() + 24;
    captureB.setBounds (x, 50, 170, 44);
    songB.setBounds (x, 104, 170, 44);
    clearB.setBounds (gridArea().getRight() - 150, gridArea().getY() - 40, 150, 32);
}

void BlocksPage::refresh() { repaint(); }

void BlocksPage::tick()
{
    const int c = ctx.engine.uiSongCol.load(), q = ctx.engine.uiQueued.load(), b = ctx.engine.uiBlock.load();
    if (c != lastCol || q != lastQueued || b != lastBlock)
    {
        lastCol = c; lastQueued = q; lastBlock = b;
        repaint();
    }
}

void BlocksPage::capture()
{
    auto h = ctx.engine.takeCapture();
    if (h.isEmpty()) { ctx.say (T ("Rien à capturer : joue d'abord une suite aux pads.")); return; }
    auto& row = ctx.project.song[0];
    int start = 0;
    for (int c = 0; c < kSongCols; ++c) if (row[(size_t) c] >= 0) start = c + 1;
    if (start + h.size() > kSongCols) start = 0;
    const int n = juce::jmin (h.size(), kSongCols - start);
    for (int i = 0; i < n; ++i) row[(size_t) (start + i)] = h[h.size() - n + i];
    ctx.say (T ("Capturé : ") + juce::String (n) + T (" blocs sur la ligne 1"));
    ctx.commit();
}

void BlocksPage::placeAt (juce::Point<int> p, bool erase)
{
    for (int row = 0; row < kSongRows; ++row)
        for (int c = 0; c < kSongCols; ++c)
            if (cellRect (row, c).expanded (2).contains (p))
            {
                if (dragRow >= 0 && row != dragRow) return;
                auto& cell = ctx.project.song[(size_t) row][(size_t) c];
                const int v = erase ? -1 : ctx.brush;
                if (cell != v) { cell = v; ctx.commit(); }
                dragRow = row;
                return;
            }
}

void BlocksPage::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < kBlocks; ++i)
        if (padRect (i).contains (e.getPosition()))
        {
            if (ctx.project.blocks[(size_t) i].isEmpty())
            {
                ctx.say (T ("Le bloc ") + blockLetter (i) + T (" est vide : fais un stack puis « Copier vers » ") + blockLetter (i));
                return;
            }
            ctx.brush = i;
            ctx.engine.queuePad (i);
            if (onTransportChanged) onTransportChanged();
            repaint();
            return;
        }
    dragRow = -1;
    dragErase = e.mods.isPopupMenu();
    placeAt (e.getPosition(), dragErase);
}

void BlocksPage::mouseDrag (const juce::MouseEvent& e)
{
    placeAt (e.getPosition(), dragErase);
}
}
