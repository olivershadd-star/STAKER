#pragma once
#include "Engine.h"
#include "Library.h"

namespace emp
{
// ----------------------------------------------------------------------------
//  Exports
//   - WAV : rendu du bloc (ou du morceau) avec effets et séquençage
//   - Projet Ableton : dossier "<Nom> Project" avec un .als et une piste par
//     ligne, chaque ligne rendue en WAV avec ses effets et son séquençage.
//     Le .als est fabriqué à partir d'un modèle tiré de ton Live :
//     Documents/ANKS Labs/Empileur/modele.als (un set vide avec UNE piste
//     audio contenant UN clip audio).
// ----------------------------------------------------------------------------
struct Exporter
{
    static constexpr double kRate = 48000.0;

    static juce::File templateFile() { return appDataDir().getChildFile ("modele.als"); }

    // chaque fonction renvoie un message pour l'utilisateur ("" = rien à signaler)
    static juce::String exportBlockWav (const Project& p, LoopCache& cache, int block, int cycles, const juce::File& dest,
                                        std::function<void (double)> progress = {});
    static juce::String exportSongWav (const Project& p, LoopCache& cache, const juce::File& dest,
                                       std::function<void (double)> progress = {});
    static juce::String exportAbleton (const Project& p, LoopCache& cache, const Dictionary& dict, int block,
                                       const juce::File& parentDir, const juce::String& name,
                                       std::function<void (double)> progress = {});

    static bool writeWav (const juce::AudioBuffer<float>& buf, double rate, const juce::File& f);
    static bool writeAls (const juce::File& templateAls, const juce::File& out, double bpm,
                          const juce::Array<std::pair<juce::String, juce::File>>& tracks, double beats,
                          juce::String& error);
};
}
