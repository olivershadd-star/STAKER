#include "LibraryPanel.h"

namespace emp
{
static constexpr int kRoleRowH = 28;

LibraryPanel::LibraryPanel (AppContext& c) : ctx (c)
{
    search.setTextToShowWhenEmpty (T ("rechercher : kick ISR 130…"), col::dim);
    search.setFont (uiFont (14.0f));
    search.onTextChange = [this] { rebuild(); };
    addAndMakeVisible (search);

    oneShots.setTooltip (T ("Montrer aussi les one-shots"));
    oneShots.onClick = [this] { rebuild(); };
    addAndMakeVisible (oneShots);

    addAndMakeVisible (roles);
    list.setModel (this);
    list.setRowHeight (44);
    list.setColour (juce::ListBox::backgroundColourId, col::side);
    addAndMakeVisible (list);

    ctx.library.addChangeListener (this);
    rebuild();
}

LibraryPanel::~LibraryPanel()
{
    ctx.library.removeChangeListener (this);
}

void LibraryPanel::changeListenerCallback (juce::ChangeBroadcaster*)
{
    if (! ctx.library.isScanning() || ctx.library.size() != lastSize) rebuild();
    repaint();
}

void LibraryPanel::rebuild()
{
    all = ctx.library.getLoops();
    lastSize = all.size();

    // compte par rôle
    roleRows.clear();
    std::map<juce::String, int> counts;
    const bool withOneShots = oneShots.getToggleState();
    for (auto& l : all) if (l.isLoop || withOneShots) counts[l.role]++;
    roleRows.add ({ "*", T ("Tout"), 0 });
    for (auto& r : ctx.library.dict.roles)
        if (counts[r.id] > 0) roleRows.add ({ r.id, r.label, counts[r.id] });
    if (counts[""] > 0) roleRows.add ({ "", T ("Non classé"), counts[""] });
    for (auto& [k, v] : counts) roleRows.getReference (0).count += v;

    // filtre
    auto q = juce::StringArray::fromTokens (search.getText().toLowerCase(), " ", "");
    q.removeEmptyStrings();
    shown.clear();
    for (auto& l : all)
    {
        if (! l.isLoop && ! withOneShots) continue;
        if (role != "*" && l.role != role) continue;
        bool ok = true;
        const auto hay = (l.relDir + " " + l.name + " " + l.pack + " " + l.styles.joinIntoString (" ")).toLowerCase();
        for (auto& w : q) if (! hay.contains (w)) { ok = false; break; }
        if (ok) shown.add (l);
        if (shown.size() >= 5000) break;
    }
    list.updateContent();
    list.repaint();
    resized();
    repaint();
}

void LibraryPanel::refresh() { list.repaint(); }

void LibraryPanel::paint (juce::Graphics& g)
{
    g.fillAll (col::side);
    g.setColour (col::border);
    g.fillRect (getWidth() - 1, 0, 1, getHeight());
    g.setColour (col::text);
    g.setFont (uiFont (15.0f, true));
    g.drawText (T ("Bibliothèque"), 14, 10, 200, 22, juce::Justification::centredLeft);

    g.setFont (uiFont (12.0f));
    g.setColour (col::muted);
    juce::String info;
    if (! ctx.library.getRoot().isDirectory())
        info = T ("Choisis ton dossier de loops : menu ☰ > Bibliothèque");
    else if (ctx.library.isScanning())
        info = T ("Analyse… ") + juce::String (juce::roundToInt (ctx.library.progress() * 100)) + " %";
    else
        info = juce::String (shown.size()) + T (" fichiers · glisser sur une ligne");
    g.drawFittedText (info, 14, getHeight() - 28, getWidth() - 28, 22, juce::Justification::centredLeft, 1);
}

void LibraryPanel::resized()
{
    auto r = getLocalBounds().reduced (12, 0);
    r.removeFromTop (38);
    search.setBounds (r.removeFromTop (34));
    r.removeFromTop (4);
    oneShots.setBounds (r.removeFromTop (26));
    r.removeFromTop (4);
    const int rh = juce::jmin ((int) roleRows.size(), 14) * kRoleRowH;
    roles.setBounds (r.removeFromTop (rh));
    r.removeFromTop (8);
    r.removeFromBottom (32);
    list.setBounds (r);
}

void LibraryPanel::Roles::paint (juce::Graphics& g)
{
    auto& rows = owner.roleRows;
    for (int i = 0; i < juce::jmin (14, rows.size()); ++i)
    {
        juce::Rectangle<int> r (0, i * kRoleRowH, getWidth(), kRoleRowH - 2);
        const bool sel = rows[i].id == owner.role;
        if (sel) { g.setColour (col::amberBg); g.fillRoundedRectangle (r.toFloat(), 5); }
        g.setColour (sel ? col::amber : col::text);
        g.setFont (uiFont (14.0f));
        g.drawText (rows[i].label, r.reduced (8, 0), juce::Justification::centredLeft);
        g.setColour (col::muted);
        g.setFont (monoFont (12.0f));
        g.drawText (juce::String (rows[i].count), r.reduced (8, 0), juce::Justification::centredRight);
    }
}

void LibraryPanel::Roles::mouseUp (const juce::MouseEvent& e)
{
    const int i = e.y / kRoleRowH;
    if (i >= 0 && i < owner.roleRows.size())
    {
        owner.role = owner.roleRows[i].id;
        owner.rebuild();
    }
}

void LibraryPanel::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= shown.size()) return;
    const auto& l = shown.getReference (row);
    juce::Rectangle<float> r (0, 2, (float) w, (float) h - 4);
    g.setColour (selected ? col::panel2 : col::cell);
    g.fillRoundedRectangle (r, 5);
    g.setColour (col::border);
    g.drawRoundedRectangle (r.reduced (0.5f), 5, 1);

    // bouton pré-écoute
    juce::Rectangle<float> pb (8, (float) h * 0.5f - 13, 26, 26);
    const bool playing = l.path == playingPath && ctx.engine.isPreviewing();
    g.setColour (playing ? col::amber : col::border2);
    g.drawEllipse (pb, 1.2f);
    juce::Path p;
    if (playing) p.addRectangle (pb.reduced (8.5f));
    else p.addTriangle (pb.getX() + 10, pb.getY() + 8, pb.getX() + 10, pb.getBottom() - 8, pb.getRight() - 7, pb.getCentreY());
    g.setColour (playing ? col::amber : col::text);
    g.fillPath (p);

    g.setColour (col::text);
    g.setFont (uiFont (13.0f));
    g.drawText (l.name, 42, 4, w - 48, 20, juce::Justification::centredLeft, true);
    g.setColour (col::muted);
    g.setFont (uiFont (11.5f));
    juce::String meta = l.isLoop ? juce::String (l.bars) + " mes" : T ("one-shot");
    meta << T (" · ") << l.keyLabel();
    if (l.bpm > 0) meta << T (" · ") << juce::roundToInt (l.bpm) << (l.bpmGuessed ? "?" : "");
    if (l.pack.isNotEmpty()) meta << T (" · ") << l.pack;
    g.drawText (meta, 42, h / 2 + 1, w - 48, 16, juce::Justification::centredLeft, true);
}

void LibraryPanel::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= shown.size()) return;
    const auto& l = shown.getReference (row);
    if (e.x < 40)
    {
        if (l.path == playingPath && ctx.engine.isPreviewing())
        {
            ctx.engine.stopPreview();
            playingPath = {};
        }
        else
        {
            ctx.engine.preview (l.path, ctx.project.bpm, l.bars, l.isLoop && l.bpm > 0, isPercussiveRole (l.role));
            playingPath = l.path;
        }
        list.repaint();
    }
    else if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        m.addItem (1, T ("Mettre sur la ligne sélectionnée (") + juce::String (ctx.selectedLine + 1) + ")");
        m.addItem (2, T ("Mettre sur la première ligne vide"));
        m.addItem (3, T ("Montrer dans l'explorateur"));
        const auto info = l;
        m.showMenuAsync ({}, [this, info] (int r)
        {
            if (r == 1) ctx.putLoop (info, ctx.selectedLine);
            if (r == 2) ctx.putLoop (info, -1);
            if (r == 3) juce::File (info.path).revealToUser();
        });
    }
}

void LibraryPanel::listBoxItemDoubleClicked (int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < shown.size())
        ctx.putLoop (shown.getReference (row), ctx.line().isEmpty() ? ctx.selectedLine : -1);
}

juce::var LibraryPanel::getDragSourceDescription (const juce::SparseSet<int>& rows)
{
    if (rows.isEmpty()) return {};
    const int r = rows[0];
    if (r < 0 || r >= shown.size()) return {};
    return "loop:" + shown.getReference (r).path;
}

juce::String LibraryPanel::getTooltipForRow (int row)
{
    if (row < 0 || row >= shown.size()) return {};
    const auto& l = shown.getReference (row);
    return l.relDir + "/" + l.name + (l.styles.isEmpty() ? juce::String() : "\nStyles : " + l.styles.joinIntoString (", "))
           + T ("\nDouble-clic : mettre sur une ligne · clic droit : options");
}
}
