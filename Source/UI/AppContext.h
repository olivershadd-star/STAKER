#pragma once
#include "../Model.h"
#include "../Library.h"
#include "../Stretch.h"
#include "../Engine.h"
#include "../Generator.h"
#include "Theme.h"

namespace emp
{
// Tout l'état partagé par les pages
struct AppContext : public juce::ChangeBroadcaster
{
    AppContext() : cache (library.formats), engine (cache), gen (library) {}

    Project project;
    Library library;
    LoopCache cache;
    Engine engine;
    Generator gen;
    int selectedLine = 0;
    int brush = 0;                       // bloc posé sur la grille du morceau
    juce::String status;                 // message affiché en bas

    // à appeler après toute modification du projet
    void commit()
    {
        engine.setProject (project);
        sendSynchronousChangeMessage();
    }
    void say (const juce::String& s) { status = s; sendSynchronousChangeMessage(); }

    BlockState& block() { return project.current(); }
    LineState& line() { return project.current().lines[(size_t) juce::jlimit (0, kLines - 1, selectedLine)]; }

    // place une loop sur une ligne (ou la première ligne vide si line < 0)
    void putLoop (const LoopInfo& l, int lineIndex)
    {
        auto& b = block();
        if (lineIndex < 0)
            for (int i = 0; i < kLines; ++i) if (b.lines[(size_t) i].isEmpty()) { lineIndex = i; break; }
        if (lineIndex < 0) { say (T ("Les 16 lignes sont pleines.")); return; }
        auto& ls = b.lines[(size_t) lineIndex];
        const bool wasEmpty = ls.isEmpty();
        ls.setLoop (l);
        ls.styles.clear();
        for (auto& s : l.styles) ls.styles.add ("style:" + s);
        if (wasEmpty) { ls.volDb = 0; ls.pitch = 0; }
        ls.stepsEdited = false;
        b.refreshAutoSteps();
        selectedLine = lineIndex;
        commit();
    }
};
}
