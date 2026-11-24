#pragma once
#include "Model.h"
#include <deque>
#include <set>
#include <map>

namespace emp
{
// ----------------------------------------------------------------------------
//  Mise au tempo et transposition des loops (Signalsmith Stretch, MIT).
//  Chaque loop est recalculée hors du fil audio à la longueur exacte de ses
//  mesures au tempo du lecteur, puis gardée en cache.
// ----------------------------------------------------------------------------
using BufPtr = std::shared_ptr<const juce::AudioBuffer<float>>;

struct RenderKey
{
    juce::String path;
    double bpm = 128;
    int pitch = 0;
    int bars = 1;
    bool loop = true;       // false = one-shot (pas de mise au tempo)
    bool beats = false;     // true = découpe en 1/16 (percussions), false = time-stretch
    double rate = 48000;

    juce::String id() const;
};

class LoopCache : private juce::Thread,
                  private juce::AsyncUpdater
{
public:
    explicit LoopCache (juce::AudioFormatManager& formats);
    ~LoopCache() override;

    BufPtr get (const RenderKey& key);          // non bloquant : nullptr si pas prêt (calcul lancé)
    BufPtr getSync (const RenderKey& key);      // bloquant (exports)
    std::function<void()> onReady;              // appelé sur le fil de l'interface

    static BufPtr render (const juce::AudioBuffer<float>& src, double srcRate, const RenderKey& key);

private:
    void run() override;
    void handleAsyncUpdate() override;
    std::shared_ptr<juce::AudioBuffer<float>> loadSource (const juce::String& path, double& rate);
    void trim();

    juce::AudioFormatManager& formats;
    juce::CriticalSection lock;
    std::map<juce::String, BufPtr> done;
    std::map<juce::String, juce::uint32> lastUse;
    std::deque<RenderKey> queue;
    std::set<juce::String> queued, failed;
    struct Source { std::shared_ptr<juce::AudioBuffer<float>> buf; double rate = 0; };
    std::map<juce::String, Source> sources;
    juce::WaitableEvent wake;
};
}
