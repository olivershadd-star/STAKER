#include "Stretch.h"
#include <signalsmith-stretch/signalsmith-stretch.h>

namespace emp
{
juce::String RenderKey::id() const
{
    return path + "|" + juce::String (bpm, 3) + "|" + juce::String (pitch) + "|" + juce::String (bars)
           + "|" + (loop ? (beats ? "B" : "L") : "O") + "|" + juce::String ((int) rate);
}

LoopCache::LoopCache (juce::AudioFormatManager& f) : juce::Thread ("Mise au tempo"), formats (f)
{
    startThread (juce::Thread::Priority::normal);
}

LoopCache::~LoopCache()
{
    signalThreadShouldExit();
    wake.signal();
    stopThread (5000);
}

BufPtr LoopCache::get (const RenderKey& key)
{
    const auto id = key.id();
    {
        const juce::ScopedLock sl (lock);
        auto it = done.find (id);
        if (it != done.end())
        {
            lastUse[id] = juce::Time::getMillisecondCounter();
            return it->second;
        }
        if (failed.count (id) > 0) return {};
        if (queued.count (id) == 0)
        {
            queued.insert (id);
            queue.push_front (key);      // la demande la plus récente passe en premier
        }
    }
    wake.signal();
    return {};
}

std::shared_ptr<juce::AudioBuffer<float>> LoopCache::loadSource (const juce::String& path, double& rate)
{
    {
        const juce::ScopedLock sl (lock);
        auto it = sources.find (path);
        if (it != sources.end()) { rate = it->second.rate; return it->second.buf; }
    }
    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (juce::File (path)));
    if (r == nullptr || r->lengthInSamples <= 0) return {};
    const int len = (int) juce::jmin<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 120));
    auto b = std::make_shared<juce::AudioBuffer<float>> (2, len);
    r->read (b.get(), 0, len, 0, true, true);
    if (r->numChannels == 1) b->copyFrom (1, 0, *b, 0, 0, len);
    rate = r->sampleRate;
    const juce::ScopedLock sl (lock);
    if (sources.size() > 200) sources.clear();
    sources[path] = { b, rate };
    return b;
}

BufPtr LoopCache::getSync (const RenderKey& key)
{
    const auto id = key.id();
    {
        const juce::ScopedLock sl (lock);
        auto it = done.find (id);
        if (it != done.end()) return it->second;
    }
    double rate = 0;
    auto src = loadSource (key.path, rate);
    if (src == nullptr) return {};
    auto out = render (*src, rate, key);
    const juce::ScopedLock sl (lock);
    done[id] = out;
    lastUse[id] = juce::Time::getMillisecondCounter();
    return out;
}

static void resample (const juce::AudioBuffer<float>& src, double speed, juce::AudioBuffer<float>& out)
{
    for (int c = 0; c < 2; ++c)
    {
        juce::LagrangeInterpolator interp;
        interp.process (speed, src.getReadPointer (c), out.getWritePointer (c), out.getNumSamples(), src.getNumSamples(), 0);
    }
}

BufPtr LoopCache::render (const juce::AudioBuffer<float>& src, double srcRate, const RenderKey& key)
{
    const int inLen = src.getNumSamples();
    if (inLen < 16) return {};

    // One-shot : simple transposition par rééchantillonnage (comme un sampler)
    if (! key.loop)
    {
        const double speed = srcRate / key.rate * std::pow (2.0, key.pitch / 12.0);
        auto out = std::make_shared<juce::AudioBuffer<float>> (2, juce::jmax (1, (int) std::floor (inLen / speed)));
        resample (src, speed, *out);
        return out;
    }

    // Loop : longueur exacte des mesures au tempo du lecteur
    const int outLen = juce::jmax (16, (int) std::llround (key.bars * 4.0 * 60.0 / key.bpm * key.rate));

    // Mode Beats : la loop est découpée en doubles-croches et chaque tranche est
    // recalée sur la grille (comme le mode Beats d'Ableton) : les attaques restent nettes.
    if (key.beats)
    {
        const double speed = srcRate / key.rate * std::pow (2.0, key.pitch / 12.0);
        juce::AudioBuffer<float> rs (2, juce::jmax (16, (int) std::floor (inLen / speed)));
        resample (src, speed, rs);
        const int rsLen = rs.getNumSamples();

        auto out = std::make_shared<juce::AudioBuffer<float>> (2, outLen);
        out->clear();
        const int slices = key.bars * kStepsPerBar;
        const int fadeIn = 16, fadeOut = 96;
        for (int k = 0; k < slices; ++k)
        {
            const int s0 = (int) std::llround ((double) k * rsLen / slices);
            const int s1 = (int) std::llround ((double) (k + 1) * rsLen / slices);
            const int d0 = (int) std::llround ((double) k * outLen / slices);
            const int d1 = (int) std::llround ((double) (k + 1) * outLen / slices);
            const int dstLen = d1 - d0;
            const int srcLen = juce::jmin (s1, rsLen) - s0;
            const int n = juce::jmin (dstLen, srcLen);
            if (n <= 0) continue;
            const bool exact = srcLen == dstLen;
            for (int c = 0; c < 2; ++c)
            {
                auto* o = out->getWritePointer (c, d0);
                const auto* i = rs.getReadPointer (c, s0);
                for (int x = 0; x < n; ++x)
                {
                    float g = 1.0f;
                    if (! exact && k > 0 && x < fadeIn) g = (float) x / fadeIn;
                    const int fromEnd = n - x;
                    // tranche coupée ou plus courte que sa case : on éteint sa fin sans clic
                    if (! exact && fromEnd < fadeOut) g *= (float) fromEnd / fadeOut;
                    o[x] = i[x] * g;
                }
            }
        }
        return out;
    }

    // Mode Texture : time-stretch Signalsmith (sons tenus, basses, nappes)
    const double semis = key.pitch + 12.0 * std::log2 (srcRate / key.rate);
    if (std::abs (semis) < 1e-6 && inLen == outLen)
        return std::make_shared<juce::AudioBuffer<float>> (src);

    // on entoure la loop de sa fin et de son début pour qu'elle boucle sans clic
    const int pad = juce::jmin (inLen, 16384);
    const int padOut = (int) std::llround ((double) pad * outLen / inLen);
    juce::AudioBuffer<float> in (2, inLen + 2 * pad);
    for (int c = 0; c < 2; ++c)
    {
        in.copyFrom (c, 0, src, c, inLen - pad, pad);
        in.copyFrom (c, pad, src, c, 0, inLen);
        in.copyFrom (c, pad + inLen, src, c, 0, pad);
    }
    juce::AudioBuffer<float> tmp (2, outLen + 2 * padOut);

    signalsmith::stretch::SignalsmithStretch<float> stretch;
    stretch.presetDefault (2, (float) key.rate);
    stretch.setTransposeSemitones ((float) semis);

    float* inPtr[2]  = { in.getWritePointer (0), in.getWritePointer (1) };
    float* outPtr[2] = { tmp.getWritePointer (0), tmp.getWritePointer (1) };
    const bool ok = stretch.exact (inPtr, in.getNumSamples(), outPtr, tmp.getNumSamples());

    auto out = std::make_shared<juce::AudioBuffer<float>> (2, outLen);
    if (! ok)
    {
        // loop trop courte pour l'algorithme : rééchantillonnage simple
        resample (src, (double) inLen / outLen, *out);
        return out;
    }
    for (int c = 0; c < 2; ++c)
        out->copyFrom (c, 0, tmp, c, padOut, outLen);
    return out;
}

void LoopCache::run()
{
    while (! threadShouldExit())
    {
        RenderKey key;
        bool have = false;
        {
            const juce::ScopedLock sl (lock);
            if (! queue.empty())
            {
                key = queue.front();
                queue.pop_front();
                have = true;
            }
        }
        if (! have) { wake.wait (200); continue; }

        double rate = 0;
        auto src = loadSource (key.path, rate);
        BufPtr out = src != nullptr ? render (*src, rate, key) : BufPtr();
        {
            const juce::ScopedLock sl (lock);
            const auto id = key.id();
            queued.erase (id);
            if (out != nullptr)
            {
                done[id] = out;
                lastUse[id] = juce::Time::getMillisecondCounter();
            }
            else failed.insert (id);
        }
        trim();
        triggerAsyncUpdate();
    }
}

void LoopCache::trim()
{
    const juce::ScopedLock sl (lock);
    while (done.size() > 400)
    {
        auto oldest = lastUse.begin();
        for (auto it = lastUse.begin(); it != lastUse.end(); ++it)
            if (it->second < oldest->second) oldest = it;
        done.erase (oldest->first);
        lastUse.erase (oldest);
    }
}

void LoopCache::handleAsyncUpdate()
{
    if (onReady) onReady();
}
}
