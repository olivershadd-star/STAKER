#pragma once
#include "Model.h"
#include "Stretch.h"
#include "Effects.h"

namespace emp
{
// ----------------------------------------------------------------------------
//  Moteur de lecture.
//   - Le tempo est maître ; chaque ligne joue sa loop recalculée à ce tempo.
//   - Pas de 1/16. Un pas allumé relance la loop depuis son début ; elle joue
//     jusqu'à sa fin puis se tait si rien ne la relance.
//   - Un "segment" = ce qui tourne en ce moment : le bloc édité (Stack),
//     le pad lancé (Pads) ou une colonne du morceau (Morceau).
//   - Un enchaînement se fait toujours en fin de segment.
// ----------------------------------------------------------------------------
class Engine : public juce::AudioSource
{
public:
    enum class Mode { Stack, Pads, Song };

    Engine (LoopCache& cache, bool offline = false);
    ~Engine() override;

    // ---- fil de l'interface
    void setProject (const Project& p);         // à appeler après chaque changement
    void resolveBuffers();                      // relie les loops calculées (appelé régulièrement)
    void play (Mode m, int startBlock = -1);
    void stop();
    void pause();
    bool isPlaying() const { return playing.load(); }
    bool isPaused() const { return paused.load(); }
    Mode getMode() const { return mode.load(); }
    void queuePad (int block);
    juce::Array<int> takeCapture();              // dernière suite jouée aux pads
    void preview (const juce::String& path, double bpm, int bars, bool loop, bool beats);
    void stopPreview();
    bool isPreviewing() const { return previewOn.load(); }

    // ---- retour visuel
    std::atomic<int> uiBlock { -1 }, uiStep { -1 }, uiSongCol { -1 }, uiQueued { -1 };
    std::atomic<int> uiSegSteps { 16 };
    std::atomic<float> uiLevel[kLines] {};

    // ---- rendu hors ligne (exports)
    double offlineRate = 48000;
    void prepareOffline (double sampleRate);
    // rend un bloc (cycles répétés) ; onlyLine >= 0 : une seule ligne (stem)
    void renderBlock (int block, int cycles, juce::AudioBuffer<float>& out, int onlyLine = -1);
    void renderSong (juce::AudioBuffer<float>& out);
    int blockLengthSamples (int block, int cycles) const;
    int songLengthSamples() const;

    // ---- AudioSource
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void releaseResources() override {}
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& info) override;

private:
    struct LineRt
    {
        BufPtr buf;
        juce::String bufId;
        bool active = false;
        double pos = 0;
        // beat juggling : lecture depuis une platine, à l'envers, ou avec un mouvement
        bool juggle = false, reverse = false;
        int move = 0;
        float amount = 0.4f;
        double base = 0, evLen = 0, elapsed = 0;
        std::array<std::unique_ptr<Effect>, kFxSlots> fx;
        std::array<juce::String, kFxSlots> fxType;
    };

    void render (float* L, float* R, int n);
    void onStepStart();
    void nextSegment (bool first);
    void setSegmentBlocks (const juce::Array<int>& b, int steps);
    RenderKey keyFor (const LineState& l) const;
    void syncEffects();

    LoopCache& cache;
    const bool isOffline;

    juce::SpinLock lock;
    std::unique_ptr<Project> proj, trash;
    std::array<std::array<LineRt, kLines>, kBlocks> rt;
    std::vector<std::unique_ptr<Effect>> fxTrash;

    double sampleRate = 48000;
    int blockSize = 512;
    std::atomic<bool> playing { false }, paused { false };
    std::atomic<Mode> mode { Mode::Stack };

    // position
    juce::Array<int> segBlocks;
    int segSteps = 16, segStep = 0, songCol = -1;
    double inStep = 0;
    bool stepStart = true;
    int padActive = -1;
    std::atomic<int> padQueued { -1 };
    juce::Array<int> history;
    int onlyLine = -1;

    // pré-écoute
    BufPtr previewBuf;
    RenderKey previewKey;
    std::atomic<bool> previewOn { false };
    double previewPos = 0;

    juce::AudioBuffer<float> tmp;
    double ppq = 0;                 // position musicale (en noires) transmise aux effets
};
}
