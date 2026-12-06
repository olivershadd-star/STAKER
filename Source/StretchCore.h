#pragma once
// Mise au tempo Signalsmith, isolée de JUCE (ce fichier n'inclut aucun en-tête JUCE :
// le module juce_dsp utilisé par les effets ANKS et Signalsmith ne cohabitent pas
// dans une même unité de compilation).
namespace emp
{
bool stretchExact (float* const* in, int inLen, float* const* out, int outLen,
                   int channels, float sampleRate, float semitones);
}
