#pragma once
#include "Model.h"

namespace emp
{
// ----------------------------------------------------------------------------
//  Banque d'effets de Stacker
//   - la suite ANKS FX (dépôt ANKS-FX-SUITE), hébergée telle quelle
//   - Fragment (dépôt FRAGMENT-ENGINE)
//   - Compresseur, Punch, Delay synchro (propres à Stacker)
//  Chaque réglage est stocké en valeur normalisée 0..1, repéré par son identifiant.
// ----------------------------------------------------------------------------
struct FxTransport
{
    double bpm = 120.0;
    double ppq = 0.0;        // position en noires depuis le départ de la lecture
    bool playing = false;
};

struct FxParam
{
    enum Kind { Knob, Choice, Toggle };
    juce::String id, name;
    Kind kind = Knob;
    float def = 0.5f;
    juce::StringArray choices;
    std::function<juce::String (float)> text;     // valeur affichée (fil de l'interface)
};

struct FxType
{
    juce::String id, label, group;
    std::vector<FxParam> params;
    int indexOf (const juce::String& paramId) const;
};

// Liste des effets disponibles (construite au premier appel, sur le fil de l'interface)
const std::vector<FxType>& fxTypes();
const FxType* findFxType (const juce::String& id);
juce::String fxParamText (const FxType& t, int param, float v);

// Remet un emplacement en ordre : anciens noms d'effets, réglages manquants ou en trop
void conformSlot (FxSlot& slot);
void setSlotType (FxSlot& slot, const juce::String& typeId);

class Effect
{
public:
    virtual ~Effect() = default;
    virtual void prepare (double sampleRate, int maxBlock) = 0;
    virtual void reset() {}
    // traitement en place, stéréo ; p = réglages normalisés dans l'ordre de FxType::params
    virtual void process (float* L, float* R, int n, const std::vector<float>& p, const FxTransport& t) = 0;
};

std::unique_ptr<Effect> createEffect (const juce::String& id);

// Hébergement (AnksHost.cpp, FragmentFx.cpp)
void addAnksTypes (std::vector<FxType>& out);
std::unique_ptr<Effect> createAnksEffect (const juce::String& id);
FxType fragmentType();
std::unique_ptr<Effect> createFragmentEffect();
}
