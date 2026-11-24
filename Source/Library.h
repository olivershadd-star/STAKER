#pragma once
#include "Model.h"

namespace emp
{
// ----------------------------------------------------------------------------
//  Dictionnaire : rôles (instruments), styles, préfixes de packs, recettes.
//  Fichier modifiable : Documents/ANKS Labs/Empileur/dictionnaire.json
// ----------------------------------------------------------------------------
struct Dictionary
{
    struct Role  { juce::String id, label; juce::StringArray words; };
    struct Style { juce::String id; juce::StringArray words; };
    struct Pack  { juce::String prefix, name; juce::StringArray styles; };

    juce::Array<Role> roles;
    juce::Array<Style> styles;
    juce::Array<Pack> packs;
    std::map<juce::String, juce::StringArray> recipes;    // style -> rôles

    void loadOrCreate();                 // lit le fichier, le crée s'il manque
    juce::File file() const { return appDataDir().getChildFile ("dictionnaire.json"); }

    juce::String roleLabel (const juce::String& id) const;
    juce::String findRole (const juce::String& token) const;      // "" si rien
    juce::String findStyle (const juce::String& text) const;      // cherche un style dans un texte
    const Pack* findPack (const juce::String& prefix) const;
    juce::StringArray recipeFor (const juce::StringArray& styleIds) const;

    static juce::String defaultJson();
};

// ----------------------------------------------------------------------------
//  Bibliothèque : index de la banque de loops (scan en arrière-plan + cache)
// ----------------------------------------------------------------------------
class Library : public juce::ChangeBroadcaster,
                private juce::Thread
{
public:
    Library();
    ~Library() override;

    Dictionary dict;

    void setRoot (const juce::File& dir);         // mémorise et lance un scan
    juce::File getRoot() const { return root; }
    void rescan();
    bool isScanning() const { return isThreadRunning(); }
    float progress() const { return scanProgress.load(); }

    juce::Array<LoopInfo> getLoops() const;       // copie (thread-safe)
    int size() const;
    bool findByPath (const juce::String& path, LoopInfo& out) const;

    // Analyse d'un nom de fichier (public pour les tests)
    static void parseName (const juce::String& fileName, double& bpm, int& key, bool& minor);
    static int estimateBars (double seconds, double& bpm, bool& guessed);

    juce::AudioFormatManager formats;

private:
    void run() override;
    void loadCache();
    void saveCache();
    LoopInfo analyse (const juce::File& f, const juce::File& base, juce::AudioFormatManager& fm,
                      const std::map<juce::String, LoopInfo>& previous) const;

    juce::File root;
    juce::Array<LoopInfo> loops;
    std::map<juce::String, int> pathIndex;
    juce::CriticalSection lock;
    std::atomic<float> scanProgress { 0.0f };
};
}
