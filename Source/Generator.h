#pragma once
#include "Library.h"

namespace emp
{
// ----------------------------------------------------------------------------
//  Générateur texte (sans IA) : lit la demande avec le dictionnaire, tire des
//  loops au hasard dans les bons rôles et les bons styles.
//   « stack électro-indus à 128 »      -> nouveau stack selon la recette du style
//   « kick dur, basse roulante, noise » -> ces rôles-là
//   « change la basse » / « swipe tout » -> nouveau tirage, même demande
//   « ajoute une nappe », « enlève le hi-hat », « garde kick et basse »
//   « ISR », « dossier acid »           -> filtre par pack ou par dossier
// ----------------------------------------------------------------------------
class Generator
{
public:
    explicit Generator (Library& lib) : library (lib) {}

    struct Result { juce::String message; bool changed = false; double bpm = 0; };

    Result run (const juce::String& text, BlockState& block, double currentBpm, int selectedLine);
    bool swipeLine (BlockState& block, int line, double bpm);

private:
    struct Request
    {
        juce::StringArray roles, styles, packs, words;
        double bpm = 0;
    };
    Request parse (const juce::String& text) const;
    bool pick (const juce::String& role, const juce::StringArray& filters, double bpm,
               const juce::String& avoidPath, LoopInfo& out);
    static juce::StringArray filtersOf (const Request& r);

    Library& library;
    juce::Random rng;
    juce::Array<LoopInfo> loops;     // copie locale pendant un tirage
    juce::StringArray used;          // loops déjà dans le stack (évite les doublons)
};
}
