#pragma once
#include <JuceHeader.h>
#include <array>

// ============================================================================
//  Stacker — modèle de données (ANKS Labs)
//  Un "bloc" = un stack de 16 lignes + leur séquençage. 8 blocs (A–H).
//  Le morceau = une grille de 4 lignes × 32 pas, chaque pas = un bloc.
// ============================================================================

namespace emp
{
// Texte UTF-8 (accents) -> juce::String
inline juce::String T (const char* utf8) { return juce::String::fromUTF8 (utf8); }

constexpr int kLines        = 16;
constexpr int kStepsPerBar  = 16;
constexpr int kMaxBars      = 8;
constexpr int kMaxSteps     = kStepsPerBar * kMaxBars;
constexpr int kBlocks       = 8;
constexpr int kFxSlots      = 4;
constexpr int kFxParams     = 4;
constexpr int kSongRows     = 4;
constexpr int kSongCols     = 32;

juce::String blockLetter (int index);              // 0 -> "A"
juce::String keyName (int semitone, bool minor);    // 5,true -> "Fa m"

// Une loop de la bibliothèque (fiche)
struct LoopInfo
{
    juce::String path;          // chemin complet
    juce::String name;          // nom sans extension
    juce::String relDir;        // dossier relatif à la racine
    juce::String pack;          // préfixe de pack (ISR, HTD…)
    juce::String role;          // kick, snare, basse…
    bool isLoop = true;         // loop ou one-shot
    juce::StringArray styles;   // styles (via préfixes de packs et dossiers)
    double bpm = 0;             // BPM d'origine (lu ou estimé)
    bool bpmGuessed = false;
    int keySemitone = -1;       // 0 = Do … 11 = Si, -1 = inconnue
    bool keyMinor = false;
    int bars = 1;
    double seconds = 0;
    juce::int64 modTime = 0;

    juce::String keyLabel() const { return keySemitone < 0 ? T ("—") : keyName (keySemitone, keyMinor); }
    juce::var toVar() const;
    static LoopInfo fromVar (const juce::var&);
};

struct FxSlot
{
    juce::String type;                          // "" = vide
    bool on = true;
    std::array<float, kFxParams> params { 0.5f, 0.5f, 0.5f, 0.5f };   // 0..1
};

struct LineState
{
    juce::String path;          // fichier de la loop ("" = ligne vide)
    juce::String name, role, pack;
    juce::StringArray styles;   // demande d'origine (pour le swipe)
    int bars = 1;
    double srcBpm = 0;
    int keySemitone = -1;
    bool keyMinor = false;

    float volDb = 0.0f;         // -60..+6
    float pan = 0.0f;           // -1..+1
    int pitch = 0;              // demi-tons -12..+12
    bool mute = false, solo = false;

    std::array<bool, kMaxSteps> steps {};
    bool stepsEdited = false;   // l'utilisateur a touché au séquenceur
    int patternBars = 1;        // longueur de cycle quand le motif a été écrit
    int stretchMode = 0;        // 0 = auto (selon le rôle), 1 = Beats (découpe), 2 = Texture (time-stretch)
    bool useBeats() const;

    std::array<FxSlot, kFxSlots> fx;

    bool isEmpty() const { return path.isEmpty(); }
    void clear() { *this = LineState(); }
    void setLoop (const LoopInfo&);
    void resetSteps (int cycleBars);    // départs automatiques
    int activeFxCount() const;

    juce::var toVar() const;
    static LineState fromVar (const juce::var&);
};

struct BlockState
{
    std::array<LineState, kLines> lines;
    int cycleBars() const;              // longueur de la loop la plus longue
    bool isEmpty() const;
    void refreshAutoSteps();            // après changement de longueur de cycle
    juce::var toVar() const;
    static BlockState fromVar (const juce::var&);
};

struct Project
{
    double bpm = 128.0;
    std::array<BlockState, kBlocks> blocks;
    int editBlock = 0;                                   // bloc affiché (A–H)
    std::array<std::array<int, kSongCols>, kSongRows> song;   // -1 = vide

    Project();
    BlockState& current() { return blocks[(size_t) editBlock]; }
    const BlockState& current() const { return blocks[(size_t) editBlock]; }
    int songLength() const;                              // dernière colonne utilisée + 1
    int columnBars (int col) const;                      // durée d'une colonne (0 = vide)

    juce::var toVar() const;
    void fromVar (const juce::var&);
    bool save (const juce::File&) const;
    bool load (const juce::File&);
};

// Dossier de travail : Documents/ANKS Labs/Stacker
juce::File appDataDir();

// Réglages (reglages.json)
juce::var readSetting (const juce::String& key);
void writeSetting (const juce::String& key, const juce::var& value);

// Rôles percussifs : mise au tempo par découpe en 1/16 (garde les attaques nettes)
bool isPercussiveRole (const juce::String& role);
}
