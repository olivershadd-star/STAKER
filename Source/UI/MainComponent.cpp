#include "MainComponent.h"
#include "../Exporter.h"

namespace emp
{
// ------------------------------------------------------------------ zoom
static constexpr int kDesignW = 1440, kDesignH = 900;

void applyZoom()
{
    auto& desk = juce::Desktop::getInstance();
    const int zoom = (int) readSetting ("zoom");
    double scale = 1.0;
    if (zoom > 0)
        scale = zoom / 100.0;
    else if (auto* d = desk.getDisplays().getPrimaryDisplay())
    {
        // taille de l'écran sans zoom de l'appli
        const auto area = d->userArea.toDouble() * desk.getGlobalScaleFactor();
        scale = juce::jlimit (0.5, 1.0, juce::jmin (area.getWidth() / kDesignW, (area.getHeight() - 40.0) / kDesignH));
    }
    desk.setGlobalScaleFactor ((float) scale);
}

void fitWindowToScreen (juce::Component& window)
{
    auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
    if (d == nullptr) return;
    const auto area = d->userArea;
    const int w = juce::jmin (kDesignW, area.getWidth());
    const int h = juce::jmin (kDesignH, area.getHeight() - 40);
    if (auto* rw = dynamic_cast<juce::ResizableWindow*> (&window))
        rw->setResizeLimits (juce::jmin (1100, w), juce::jmin (680, h), 6000, 4000);
    window.setBounds (juce::Rectangle<int> (w, h).withCentre (area.getCentre()).withY (area.getY() + juce::jmax (0, (area.getHeight() - 40 - h) / 2) + 32));
}

static juce::File sessionFile() { return appDataDir().getChildFile ("session.stacker"); }

// Petite fenêtre de progression pour les exports (calcul hors du fil de l'interface)
class ExportJob : public juce::ThreadWithProgressWindow
{
public:
    ExportJob (const juce::String& title, std::function<juce::String (std::function<void (double)>)> j)
        : juce::ThreadWithProgressWindow (title, true, false), job (std::move (j)) {}
    void run() override
    {
        result = job ([this] (double p) { setProgress (p); });
    }
    void threadComplete (bool) override
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Stacker", result);
        delete this;
    }
private:
    std::function<juce::String (std::function<void (double)>)> job;
    juce::String result;
};

MainComponent::MainComponent()
{
    setLookAndFeel (&look);
    juce::LookAndFeel::setDefaultLookAndFeel (&look);

    if (sessionFile().existsAsFile()) ctx.project.load (sessionFile());
    lastExportDir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    {
        auto v = juce::JSON::parse (appDataDir().getChildFile ("reglages.json"));
        if (v["exports"].toString().isNotEmpty()) lastExportDir = juce::File (v["exports"].toString());
    }

    for (juce::Component* c : { (juce::Component*) &top, (juce::Component*) &library, (juce::Component*) &stack,
                                (juce::Component*) &fx, (juce::Component*) &command, (juce::Component*) &sequencer,
                                (juce::Component*) &blocks })
        addAndMakeVisible (c);

    top.onPage = [this] (int p) { setPage (p); };
    top.onPlay = [this] { togglePlay(); };
    top.onPause = [this] { ctx.engine.pause(); refreshAll(); };
    top.onStop = [this] { ctx.engine.stop(); ctx.engine.stopPreview(); refreshAll(); };
    top.onExportWav = [this] { exportWav(); };
    top.onExportAbleton = [this] { exportAbleton(); };
    top.onMenu = [this] { showMenu(); };
    blocks.onTransportChanged = [this] { refreshAll(); };

    ctx.addChangeListener (this);
    ctx.cache.onReady = [this] { cacheReady = true; };

    // audio
    auto xml = juce::XmlDocument::parse (appDataDir().getChildFile ("audio.xml"));
    devices.initialise (0, 2, xml.get(), true);
    player.setSource (&ctx.engine);
    devices.addAudioCallback (&player);

    ctx.commit();
    setPage (0);
    setWantsKeyboardFocus (true);
    setSize (1440, 900);
    startTimerHz (30);

    if (! ctx.library.getRoot().isDirectory())
        juce::MessageManager::callAsync ([this]
        {
            ctx.say (T ("Bienvenue ! Choisis d'abord ton dossier de loops : menu ☰ > Choisir le dossier de loops."));
        });
}

MainComponent::~MainComponent()
{
    saveSession();
    stopTimer();
    devices.removeAudioCallback (&player);
    player.setSource (nullptr);
    if (auto st = devices.createStateXml()) st->writeTo (appDataDir().getChildFile ("audio.xml"));
    ctx.removeChangeListener (this);
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void MainComponent::saveSession() { ctx.project.save (sessionFile()); }

void MainComponent::paint (juce::Graphics& g) { g.fillAll (col::bg); }

void MainComponent::resized()
{
    auto r = getLocalBounds();
    top.setBounds (r.removeFromTop (70));
    const bool p0 = page == 0;
    if (p0)
    {
        command.setBounds (r.removeFromBottom (84));
        library.setBounds (r.removeFromLeft (280));
        fx.setBounds (r.removeFromRight (330));
        stack.setBounds (r);
    }
    sequencer.setBounds (getLocalBounds().withTrimmedTop (70));
    blocks.setBounds (getLocalBounds().withTrimmedTop (70));
}

void MainComponent::setPage (int p)
{
    page = p;
    for (juce::Component* c : { (juce::Component*) &library, (juce::Component*) &stack, (juce::Component*) &fx, (juce::Component*) &command })
        c->setVisible (p == 0);
    sequencer.setVisible (p == 1);
    blocks.setVisible (p == 2);
    resized();
    refreshAll();
}

void MainComponent::refreshAll()
{
    top.refresh (page);
    if (page == 0) { stack.refresh(); fx.refresh(); command.repaint(); library.refresh(); }
    if (page == 1) sequencer.refresh();
    if (page == 2) blocks.refresh();
}

void MainComponent::changeListenerCallback (juce::ChangeBroadcaster*) { refreshAll(); }

void MainComponent::timerCallback()
{
    if (++ticks % (30 * 30) == 0) saveSession();          // sauvegarde auto toutes les 30 s
    if (cacheReady) { cacheReady = false; ctx.engine.resolveBuffers(); }
    top.refresh (page);
    if (page == 0) stack.updateLevels();
    if (page == 1) sequencer.tick();
    if (page == 2) blocks.tick();
}

void MainComponent::togglePlay()
{
    if (ctx.engine.isPlaying() && ! ctx.engine.isPaused()) ctx.engine.stop();
    else if (ctx.engine.isPaused()) ctx.engine.pause();
    else ctx.engine.play (page == 2 ? Engine::Mode::Song : Engine::Mode::Stack);
    refreshAll();
}

bool MainComponent::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::spaceKey) { togglePlay(); return true; }
    return false;
}

// --------------------------------------------------------------------- menu
void MainComponent::showMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader (T ("Bibliothèque"));
    m.addItem (1, T ("Choisir le dossier de loops…"));
    m.addItem (2, T ("Réanalyser la bibliothèque"), ctx.library.getRoot().isDirectory());
    m.addItem (3, T ("Recharger le dictionnaire (packs, styles, recettes)"));
    m.addItem (4, T ("Ouvrir le dictionnaire pour le modifier"));
    m.addSectionHeader ("Ableton");
    m.addItem (5, T ("Choisir le modèle .als (set avec une piste audio et un clip)…"));
    m.addSectionHeader ("Projet");
    m.addItem (10, T ("Nouveau projet"));
    m.addItem (11, T ("Ouvrir un projet…"));
    m.addItem (12, T ("Enregistrer le projet sous…"));
    m.addSectionHeader ("Divers");
    {
        juce::PopupMenu z;
        const int cur = (int) readSetting ("zoom");
        z.addItem (300, T ("Automatique (s'adapte à l'écran)"), true, cur == 0);
        for (int pc : { 60, 70, 80, 90, 100, 110, 125, 150 })
            z.addItem (300 + pc, juce::String (pc) + " %", true, cur == pc);
        m.addSubMenu (T ("Zoom de l'interface"), z);
    }
    m.addItem (20, T ("Réglages audio…"));
    m.addItem (21, T ("Ouvrir le dossier de Stacker"));

    m.showMenuAsync (juce::PopupMenu::Options(), [this] (int r)
    {
        if (r == 1)
        {
            chooser = std::make_unique<juce::FileChooser> (T ("Dossier de loops"), ctx.library.getRoot());
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                  [this] (const juce::FileChooser& fc)
            {
                if (fc.getResult().isDirectory()) { ctx.library.setRoot (fc.getResult()); ctx.say (T ("Analyse de la bibliothèque…")); }
            });
        }
        if (r == 2) ctx.library.rescan();
        if (r == 3) { ctx.library.dict.loadOrCreate(); ctx.library.rescan(); ctx.say (T ("Dictionnaire rechargé, bibliothèque réanalysée.")); }
        if (r == 4) ctx.library.dict.file().startAsProcess();
        if (r == 5)
        {
            chooser = std::make_unique<juce::FileChooser> (T ("Modèle Ableton"), juce::File(), "*.als");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [this] (const juce::FileChooser& fc)
            {
                if (fc.getResult().existsAsFile() && fc.getResult().copyFileTo (Exporter::templateFile()))
                    ctx.say (T ("Modèle Ableton enregistré."));
            });
        }
        if (r == 10)
        {
            ctx.engine.stop();
            const double bpm = ctx.project.bpm;
            ctx.project = Project();
            ctx.project.bpm = bpm;
            ctx.selectedLine = 0;
            ctx.commit();
        }
        if (r == 11)
        {
            chooser = std::make_unique<juce::FileChooser> (T ("Ouvrir un projet"), appDataDir(), "*.stacker;*.empileur");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [this] (const juce::FileChooser& fc)
            {
                if (fc.getResult().existsAsFile())
                {
                    ctx.engine.stop();
                    if (ctx.project.load (fc.getResult())) ctx.commit();
                    else ctx.say (T ("Fichier de projet illisible."));
                }
            });
        }
        if (r == 12)
        {
            chooser = std::make_unique<juce::FileChooser> (T ("Enregistrer le projet"), appDataDir().getChildFile ("projet.stacker"), "*.stacker;*.empileur");
            chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                                  [this] (const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f != juce::File()) { ctx.project.save (f.withFileExtension ("stacker")); ctx.say (T ("Projet enregistré.")); }
            });
        }
        if (r == 20)
        {
            auto* sel = new juce::AudioDeviceSelectorComponent (devices, 0, 0, 2, 2, false, false, true, false);
            sel->setSize (520, 420);
            juce::DialogWindow::LaunchOptions o;
            o.content.setOwned (sel);
            o.dialogTitle = T ("Réglages audio");
            o.dialogBackgroundColour = col::panel;
            o.useNativeTitleBar = true;
            o.launchAsync();
        }
        if (r == 21) appDataDir().revealToUser();
        if (r >= 300 && r <= 450)
        {
            writeSetting ("zoom", r - 300);
            applyZoom();
            if (auto* w = getTopLevelComponent()) fitWindowToScreen (*w);
        }
    });
}

// --------------------------------------------------------------------- exports
void MainComponent::runJob (const juce::String& title, std::function<juce::String (std::function<void (double)>)> job)
{
    (new ExportJob (title, std::move (job)))->launchThread();
}

static void rememberExportDir (const juce::File& d)
{
    auto f = appDataDir().getChildFile ("reglages.json");
    auto v = juce::JSON::parse (f);
    if (! v.isObject()) v = juce::var (new juce::DynamicObject());
    v.getDynamicObject()->setProperty ("exports", d.getFullPathName());
    f.replaceWithText (juce::JSON::toString (v));
}

void MainComponent::exportWav()
{
    const bool song = page == 2;
    const auto stamp = juce::Time::getCurrentTime().formatted ("%Y%m%d-%H%M%S");
    const auto name = song ? "Morceau " + stamp
                           : "Stack " + blockLetter (ctx.project.editBlock) + " " + juce::String (juce::roundToInt (ctx.project.bpm)) + "bpm " + stamp;
    chooser = std::make_unique<juce::FileChooser> (T ("Enregistrer le WAV"), lastExportDir.getChildFile (name + ".wav"), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this, song] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == juce::File()) return;
        f = f.withFileExtension ("wav");
        lastExportDir = f.getParentDirectory();
        rememberExportDir (lastExportDir);
        const Project snap = ctx.project;
        auto* cache = &ctx.cache;
        runJob (T ("Export WAV"), [snap, cache, f, song] (std::function<void (double)> progress)
        {
            return song ? Exporter::exportSongWav (snap, *cache, f, progress)
                        : Exporter::exportBlockWav (snap, *cache, snap.editBlock, 1, f, progress);
        });
    });
}

void MainComponent::exportAbleton()
{
    chooser = std::make_unique<juce::FileChooser> (T ("Dossier où créer le projet Ableton"), lastExportDir);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& fc)
    {
        auto dir = fc.getResult();
        if (! dir.isDirectory()) return;
        lastExportDir = dir;
        rememberExportDir (dir);
        const Project snap = ctx.project;
        auto* cache = &ctx.cache;
        auto* dict = &ctx.library.dict;
        const auto name = "Stack " + blockLetter (snap.editBlock) + " " + juce::String (juce::roundToInt (snap.bpm)) + "bpm "
                          + juce::Time::getCurrentTime().formatted ("%Y%m%d-%H%M");
        runJob (T ("Export Ableton"), [snap, cache, dict, dir, name] (std::function<void (double)> progress)
        {
            return Exporter::exportAbleton (snap, *cache, *dict, snap.editBlock, dir, name, progress);
        });
    });
}
}
