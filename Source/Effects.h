#pragma once
#include "Model.h"

namespace emp
{
// ----------------------------------------------------------------------------
//  Banque d'effets. Chaque effet a au plus 4 réglages (0..1).
//  Pour ajouter un effet : une classe dérivée d'Effect + une entrée dans
//  fxTypes() et createEffect() (Effects.cpp). La Triple 10 se branche là.
// ----------------------------------------------------------------------------
struct FxType
{
    juce::String id, label;
    juce::StringArray params;                   // noms des réglages
    std::array<float, kFxParams> defaults;
};

const juce::Array<FxType>& fxTypes();
const FxType* findFxType (const juce::String& id);
juce::String formatFxParam (const juce::String& type, int param, float v);

class Effect
{
public:
    virtual ~Effect() = default;
    virtual void prepare (double sampleRate, int maxBlock) = 0;
    virtual void reset() {}
    // traitement en place, stéréo
    virtual void process (float* L, float* R, int n, const std::array<float, kFxParams>& p, double bpm) = 0;
};

std::unique_ptr<Effect> createEffect (const juce::String& id);
}
