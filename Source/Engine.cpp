#include "Engine.h"

namespace emp
{
using Lock = juce::SpinLock::ScopedLockType;

Engine::Engine (LoopCache& c, bool offline) : cache (c), isOffline (offline)
{
    proj = std::make_unique<Project>();
    tmp.setSize (2, 8192);
}

Engine::~Engine() = default;

// ============================================================ fil de l'interface
void Engine::setProject (const Project& p)
{
    auto fresh = std::make_unique<Project> (p);
    {
        const Lock sl (lock);
        std::swap (proj, fresh);
    }
    fresh.reset();          // l'ancienne copie est libérée hors du fil audio
    syncEffects();
    resolveBuffers();
}

RenderKey Engine::keyFor (const LineState& l) const
{
    RenderKey k;
    k.path = l.path;
    k.bpm = proj->bpm;
    k.pitch = l.pitch;
    k.bars = l.bars;
    k.loop = l.srcBpm > 0;
    k.beats = l.useBeats();
    k.rate = sampleRate;
    return k;
}

void Engine::resolveBuffers()
{
    // bloc édité en dernier : ses demandes passent en tête de file
    juce::Array<int> order;
    for (int b = 0; b < kBlocks; ++b) if (b != proj->editBlock) order.add (b);
    order.add (proj->editBlock);

    for (int b : order)
    {
        auto& block = proj->blocks[(size_t) b];
        for (int l = 0; l < kLines; ++l)
        {
            auto& ls = block.lines[(size_t) l];
            auto& r = rt[(size_t) b][(size_t) l];
            if (ls.isEmpty())
            {
                if (r.buf != nullptr)
                {
                    BufPtr old;
                    { const Lock sl (lock); std::swap (old, r.buf); r.bufId = {}; r.active = false; }
                }
                continue;
            }
            const auto key = keyFor (ls);
            const auto id = key.id();
            if (r.bufId == id) continue;
            auto buf = isOffline ? cache.getSync (key) : cache.get (key);
            if (buf != nullptr)
            {
                BufPtr old = buf;
                const Lock sl (lock);
                std::swap (old, r.buf);
                r.bufId = id;
                if (r.pos >= r.buf->getNumSamples()) r.active = false;
            }
            else if (r.bufId.isNotEmpty() && ! r.bufId.startsWith (ls.path + "|"))
            {
                // nouvelle loop pas encore prête : on coupe l'ancienne
                BufPtr old;
                const Lock sl (lock);
                std::swap (old, r.buf);
                r.bufId = {};
                r.active = false;
            }
        }
    }

    if (previewOn.load())
    {
        auto k = previewKey;
        k.bpm = proj->bpm;
        k.rate = sampleRate;
        if (auto buf = cache.get (k))
        {
            const Lock sl (lock);
            if (previewBuf != buf) { previewBuf = buf; previewPos = 0; }
        }
    }
}

void Engine::syncEffects()
{
    for (int b = 0; b < kBlocks; ++b)
        for (int l = 0; l < kLines; ++l)
            for (int s = 0; s < kFxSlots; ++s)
            {
                auto& r = rt[(size_t) b][(size_t) l];
                const auto& type = proj->blocks[(size_t) b].lines[(size_t) l].fx[(size_t) s].type;
                if (r.fxType[(size_t) s] == type) continue;
                auto fx = createEffect (type);
                if (fx != nullptr) fx->prepare (sampleRate, blockSize);
                {
                    const Lock sl (lock);
                    std::swap (fx, r.fx[(size_t) s]);
                }
                r.fxType[(size_t) s] = type;
                fx.reset();
            }
}

void Engine::play (Mode m, int startBlock)
{
    const Lock sl (lock);
    mode = m;
    for (auto& b : rt) for (auto& r : b) { r.active = false; r.pos = 0; }
    padActive = m == Mode::Pads ? (startBlock >= 0 ? startBlock : proj->editBlock) : -1;
    padQueued = -1;
    history.clear();
    segStep = 0;
    inStep = 0;
    stepStart = true;
    songCol = -1;
    segBlocks.clear();
    playing = true;
    paused = false;
    nextSegment (true);
}

void Engine::stop()
{
    const Lock sl (lock);
    playing = false;
    paused = false;
    for (auto& b : rt) for (auto& r : b) r.active = false;
    padActive = -1;
    padQueued = -1;
    uiStep = -1; uiBlock = -1; uiSongCol = -1; uiQueued = -1;
}

void Engine::pause()
{
    if (playing.load()) paused = ! paused.load();
}

void Engine::queuePad (int block)
{
    if (! playing.load() || mode.load() != Mode::Pads)
    {
        play (Mode::Pads, block);
        return;
    }
    padQueued = block;
    uiQueued = block;
}

juce::Array<int> Engine::takeCapture()
{
    const Lock sl (lock);
    return history;
}

void Engine::preview (const juce::String& path, double bpm, int bars, bool loop, bool beats)
{
    RenderKey k;
    k.path = path; k.bpm = bpm; k.bars = bars; k.loop = loop; k.beats = beats; k.rate = sampleRate;
    {
        const Lock sl (lock);
        previewKey = k;
        previewBuf = nullptr;
        previewPos = 0;
        previewOn = true;
    }
    resolveBuffers();
}

void Engine::stopPreview()
{
    BufPtr old;
    const Lock sl (lock);
    previewOn = false;
    std::swap (old, previewBuf);
}

// ============================================================ segments et pas
void Engine::setSegmentBlocks (const juce::Array<int>& b, int steps)
{
    for (int old : segBlocks)
        if (! b.contains (old))
            for (auto& r : rt[(size_t) old]) r.active = false;
    segBlocks = b;
    segSteps = juce::jmax (1, steps);
    uiSegSteps = segSteps;
}

void Engine::nextSegment (bool first)
{
    switch (mode.load())
    {
        case Mode::Stack:
        {
            const int b = proj->editBlock;
            setSegmentBlocks ({ b }, proj->blocks[(size_t) b].cycleBars() * kStepsPerBar);
            break;
        }
        case Mode::Pads:
        {
            if (! first && padQueued.load() >= 0) { padActive = padQueued.load(); padQueued = -1; }
            if (padActive < 0) padActive = proj->editBlock;
            history.add (padActive);
            if (history.size() > 64) history.remove (0);
            uiQueued = padQueued.load();
            setSegmentBlocks ({ padActive }, proj->blocks[(size_t) padActive].cycleBars() * kStepsPerBar);
            break;
        }
        case Mode::Song:
        {
            const int len = proj->songLength();
            int col = -1;
            for (int i = 0; i < len; ++i)
            {
                const int c = (first ? i : songCol + 1 + i) % juce::jmax (1, len);
                if (proj->columnBars (c) > 0) { col = c; break; }
            }
            if (col < 0) { playing = false; setSegmentBlocks ({}, kStepsPerBar); return; }
            songCol = col;
            juce::Array<int> blocks;
            for (auto& row : proj->song)
            {
                const int b = row[(size_t) col];
                if (b >= 0 && ! proj->blocks[(size_t) b].isEmpty()) blocks.addIfNotAlreadyThere (b);
            }
            setSegmentBlocks (blocks, proj->columnBars (col) * kStepsPerBar);
            uiSongCol = col;
            break;
        }
    }
}

void Engine::onStepStart()
{
    const int shown = proj->editBlock;
    int shownStep = -1;
    for (int b : segBlocks)
    {
        const auto& block = proj->blocks[(size_t) b];
        const int cyc = block.cycleBars() * kStepsPerBar;
        const int local = segStep % cyc;
        if (b == shown) shownStep = local;
        for (int l = 0; l < kLines; ++l)
        {
            const auto& ls = block.lines[(size_t) l];
            auto& r = rt[(size_t) b][(size_t) l];
            if (! ls.isEmpty() && ls.steps[(size_t) local] && r.buf != nullptr)
            {
                r.active = true;
                r.pos = 0;
            }
        }
    }
    uiStep = shownStep;
    uiBlock = segBlocks.isEmpty() ? -1 : segBlocks.getFirst();
}

void Engine::render (float* L, float* R, int n)
{
    auto* tl = tmp.getWritePointer (0);
    auto* tr = tmp.getWritePointer (1);

    for (int b : segBlocks)
    {
        const auto& block = proj->blocks[(size_t) b];
        bool anySolo = false;
        for (auto& ls : block.lines) anySolo |= (ls.solo && ! ls.isEmpty());

        for (int l = 0; l < kLines; ++l)
        {
            const auto& ls = block.lines[(size_t) l];
            auto& r = rt[(size_t) b][(size_t) l];
            if (ls.isEmpty()) continue;

            bool hasFx = false;
            for (int s = 0; s < kFxSlots; ++s)
                hasFx |= (r.fx[(size_t) s] != nullptr && ls.fx[(size_t) s].on);
            if (! r.active && ! hasFx) continue;

            juce::FloatVectorOperations::clear (tl, n);
            juce::FloatVectorOperations::clear (tr, n);
            if (r.active && r.buf != nullptr)
            {
                const int len = r.buf->getNumSamples();
                const int start = (int) r.pos;
                const int count = juce::jlimit (0, n, len - start);
                if (count > 0)
                {
                    juce::FloatVectorOperations::copy (tl, r.buf->getReadPointer (0, start), count);
                    juce::FloatVectorOperations::copy (tr, r.buf->getReadPointer (1, start), count);
                }
                r.pos += count;
                if (r.pos >= len) r.active = false;
            }

            for (int s = 0; s < kFxSlots; ++s)
                if (r.fx[(size_t) s] != nullptr && ls.fx[(size_t) s].on)
                    r.fx[(size_t) s]->process (tl, tr, n, ls.fx[(size_t) s].params, proj->bpm);

            const bool audible = onlyLine >= 0 ? (l == onlyLine)
                                               : (! ls.mute && (! anySolo || ls.solo));
            if (! audible) continue;

            const float g = juce::Decibels::decibelsToGain (ls.volDb, -60.0f);
            const float gl = g * juce::jmin (1.0f, 1.0f - ls.pan);
            const float gr = g * juce::jmin (1.0f, 1.0f + ls.pan);
            juce::FloatVectorOperations::addWithMultiply (L, tl, gl, n);
            juce::FloatVectorOperations::addWithMultiply (R, tr, gr, n);

            if (b == proj->editBlock && ! isOffline)
            {
                const float pk = juce::jmax (juce::FloatVectorOperations::findMaximum (tl, n) * gl,
                                             juce::FloatVectorOperations::findMaximum (tr, n) * gr);
                if (pk > uiLevel[l].load()) uiLevel[l] = pk;
            }
        }
    }
}

// ============================================================ audio
void Engine::prepareToPlay (int samplesPerBlockExpected, double sr)
{
    const Lock sl (lock);
    sampleRate = sr;
    blockSize = samplesPerBlockExpected;
    tmp.setSize (2, juce::jmax (8192, samplesPerBlockExpected), false, true, true);
    for (auto& b : rt)
        for (auto& r : b)
            for (auto& f : r.fx)
                if (f != nullptr) f->prepare (sr, blockSize);
}

void Engine::getNextAudioBlock (const juce::AudioSourceChannelInfo& info)
{
    info.clearActiveBufferRegion();
    if (info.buffer->getNumChannels() < 2) return;
    auto* L = info.buffer->getWritePointer (0, info.startSample);
    auto* R = info.buffer->getWritePointer (1, info.startSample);
    const int total = info.numSamples;

    const Lock sl (lock);

    // pré-écoute (en boucle, indépendante du lecteur)
    if (previewOn.load() && previewBuf != nullptr && ! isOffline)
    {
        const int len = previewBuf->getNumSamples();
        for (int i = 0; i < total && len > 0; ++i)
        {
            const int p = (int) previewPos;
            L[i] += previewBuf->getSample (0, p) * 0.8f;
            R[i] += previewBuf->getSample (1, p) * 0.8f;
            previewPos += 1;
            if (previewPos >= len) previewPos = previewKey.loop ? 0 : len - 1;
        }
        if (! previewKey.loop && previewPos >= len - 1) previewOn = false;
    }

    if (! playing.load() || paused.load() || proj == nullptr) return;

    const double spb = sampleRate * 60.0 / juce::jlimit (20.0, 400.0, proj->bpm) / 4.0;
    const int cap = tmp.getNumSamples();
    int done = 0;
    while (done < total && playing.load())
    {
        if (stepStart) { onStepStart(); stepStart = false; }
        const double remain = spb - inStep;
        int n = (int) std::ceil (remain - 1e-9);
        n = juce::jlimit (1, juce::jmin (total - done, cap), n);
        render (L + done, R + done, n);
        inStep += n;
        done += n;
        if (inStep >= spb - 1e-9)
        {
            inStep = juce::jmax (0.0, inStep - spb);
            if (++segStep >= segSteps)
            {
                segStep = 0;
                nextSegment (false);
            }
            stepStart = true;
        }
    }
}

// ============================================================ hors ligne
void Engine::prepareOffline (double sr)
{
    prepareToPlay (4096, sr);
    {
        const Lock sl (lock);
        for (auto& b : rt) for (auto& r : b) { r.bufId = {}; r.buf = nullptr; }
    }
    syncEffects();
    resolveBuffers();
}

int Engine::blockLengthSamples (int block, int cycles) const
{
    const double spb = sampleRate * 60.0 / proj->bpm / 4.0;
    return (int) std::llround (cycles * proj->blocks[(size_t) block].cycleBars() * kStepsPerBar * spb);
}

int Engine::songLengthSamples() const
{
    const double spb = sampleRate * 60.0 / proj->bpm / 4.0;
    int steps = 0;
    for (int c = 0; c < proj->songLength(); ++c)
        steps += proj->columnBars (c) * kStepsPerBar;
    return (int) std::llround (steps * spb);
}

static void runOffline (Engine& e, juce::AudioBuffer<float>& out)
{
    const int len = out.getNumSamples();
    for (int pos = 0; pos < len; pos += 4096)
    {
        juce::AudioSourceChannelInfo info (&out, pos, juce::jmin (4096, len - pos));
        e.getNextAudioBlock (info);
    }
}

void Engine::renderBlock (int block, int cycles, juce::AudioBuffer<float>& out, int line)
{
    proj->editBlock = block;
    for (auto& b : rt) for (auto& r : b) for (auto& f : r.fx) if (f != nullptr) f->reset();
    out.setSize (2, juce::jmax (1, blockLengthSamples (block, cycles)));
    out.clear();
    onlyLine = line;
    play (Mode::Stack);
    runOffline (*this, out);
    stop();
    onlyLine = -1;
}

void Engine::renderSong (juce::AudioBuffer<float>& out)
{
    for (auto& b : rt) for (auto& r : b) for (auto& f : r.fx) if (f != nullptr) f->reset();
    out.setSize (2, juce::jmax (1, songLengthSamples()));
    out.clear();
    play (Mode::Song);
    runOffline (*this, out);
    stop();
}
}
