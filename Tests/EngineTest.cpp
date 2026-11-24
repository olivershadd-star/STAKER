// Test hors ligne du moteur de l'Empileur : bibliothèque, générateur,
// mise au tempo, séquenceur, blocs, effets, exports.
#include <JuceHeader.h>
#include "Library.h"
#include "Stretch.h"
#include "Engine.h"
#include "Generator.h"
#include "Exporter.h"

using namespace emp;

static int failures = 0;
#define CHECK(cond, msg) do { if (cond) std::cout << "  ok   " << msg << "\n"; else { std::cout << "  FAIL " << msg << "\n"; ++failures; } } while (0)

static void writeLoop (const juce::File& f, double bpm, int bars, int kind)
{
    const double sr = 44100;
    const int beatLen = (int) (sr * 60.0 / bpm);
    const int len = beatLen * 4 * bars;
    juce::AudioBuffer<float> b (2, len);
    b.clear();
    juce::Random rnd (42);
    for (int i = 0; i < len; ++i)
    {
        const int inBeat = i % beatLen;
        float v = 0;
        if (kind == 0) v = inBeat < 4000 ? std::sin (inBeat * 2 * juce::MathConstants<float>::pi * 55.0f / (float) sr) * std::exp (-inBeat / 1200.0f) : 0;
        if (kind == 1) v = 0.4f * std::sin (i * 2 * juce::MathConstants<float>::pi * 87.3f / (float) sr);
        if (kind == 2) { const int s = i % (beatLen / 4); v = s < 600 ? (rnd.nextFloat() * 2 - 1) * 0.5f * std::exp (-s / 150.0f) : 0; }
        if (kind == 3) v = 0.2f * (rnd.nextFloat() * 2 - 1);
        b.setSample (0, i, v);
        b.setSample (1, i, v);
    }
    Exporter::writeWav (b, sr, f);
}

static float energy (const juce::AudioBuffer<float>& b, int start, int n)
{
    double e = 0;
    for (int i = juce::jmax (0, start); i < juce::jmin (b.getNumSamples(), start + n); ++i)
        e += std::abs (b.getSample (0, i));
    return (float) e;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    auto root = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("emp_test_lib");
    root.deleteRecursively();

    std::cout << "1. Lecture des noms de fichiers\n";
    {
        double bpm; int key; bool minor;
        Library::parseName ("HTD_Bass_Rolling_140_Fm", bpm, key, minor);
        CHECK (bpm == 140 && key == 5 && minor, "HTD_Bass_Rolling_140_Fm -> 140, Fa m");
        Library::parseName ("Loop 128bpm C#min", bpm, key, minor);
        CHECK (bpm == 128 && key == 1 && minor, "Loop 128bpm C#min -> 128, Do# m");
        Library::parseName ("ISR_Kick_Hard_130", bpm, key, minor);
        CHECK (bpm == 130 && key == -1, "ISR_Kick_Hard_130 -> 130, pas de ton");
        Library::parseName ("Pad_Am_90", bpm, key, minor);
        CHECK (bpm == 90 && key == 9 && minor, "Pad_Am_90 -> 90, La m");
        Library::parseName ("Drum Loop A 122", bpm, key, minor);
        CHECK (bpm == 122, "Drum Loop A 122 -> 122");
        Library::parseName ("Kick_A_01", bpm, key, minor);
        CHECK (key == -1, "Kick_A_01 -> pas de ton (A isolé ignoré)");
        bool guessed = false; double b0 = 0;
        CHECK (Library::estimateBars (60.0 / 128 * 16, b0, guessed) == 4 && std::abs (b0 - 128) < 0.01, "4 mesures déduites sans BPM");
    }

    std::cout << "2. Bibliothèque\n";
    writeLoop (root.getChildFile ("Kick/Loop/ISR_Kick_Hard_130.wav"), 130, 1, 0);
    writeLoop (root.getChildFile ("Basse/Loop/HTD_Bass_Rolling_140_Fm.wav"), 140, 2, 1);
    writeLoop (root.getChildFile ("Hi-hat/Loop/ISR_Hat_Metal_128.wav"), 128, 1, 2);
    writeLoop (root.getChildFile ("Percussion/Loop/XYZ_Perc_Pipes_125.wav"), 125, 4, 2);
    writeLoop (root.getChildFile ("Noise/Loop/ISR_Noise_Grind_120.wav"), 120, 4, 3);
    writeLoop (root.getChildFile ("Atmo/Loop/Factory atmo 100 bpm.wav"), 100, 2, 3);
    writeLoop (root.getChildFile ("Kick/One Shot/Kick_Shot_01.wav"), 400, 1, 0);

    Library lib;
    lib.setRoot (root);
    for (int i = 0; i < 400 && (lib.isScanning() || lib.size() == 0); ++i) juce::Thread::sleep (25);
    auto loops = lib.getLoops();
    CHECK (loops.size() == 7, "7 fichiers indexés (" + juce::String (loops.size()) + ")");
    for (auto& l : loops)
        std::cout << "       " << l.name << " | role=" << l.role << " loop=" << (int) l.isLoop << " bars=" << l.bars
                  << " bpm=" << l.bpm << " key=" << l.keyLabel() << " styles=" << l.styles.joinIntoString (",") << "\n";
    LoopInfo li;
    CHECK (lib.findByPath (root.getChildFile ("Basse/Loop/HTD_Bass_Rolling_140_Fm.wav").getFullPathName(), li) && li.bars == 2 && li.role == "basse", "basse : 2 mesures, rôle basse");
    CHECK (lib.findByPath (root.getChildFile ("Kick/One Shot/Kick_Shot_01.wav").getFullPathName(), li) && ! li.isLoop, "one-shot reconnu");
    CHECK (lib.findByPath (root.getChildFile ("Kick/Loop/ISR_Kick_Hard_130.wav").getFullPathName(), li) && li.styles.contains ("techno-indus"), "préfixe ISR -> techno-indus");

    std::cout << "3. Générateur\n";
    Generator gen (lib);
    Project p;
    auto r = gen.run (T ("Fais-moi un stack techno-indus à 128"), p.blocks[0], p.bpm, 0);
    std::cout << "       " << r.message << "\n";
    if (r.bpm > 0) p.bpm = r.bpm;
    int filled = 0; for (auto& l : p.blocks[0].lines) filled += l.isEmpty() ? 0 : 1;
    CHECK (p.bpm == 128, "tempo lu dans la demande");
    CHECK (filled >= 6, "lignes remplies (" + juce::String (filled) + ")");
    CHECK (p.blocks[0].cycleBars() == 4, "cycle = loop la plus longue (4 mesures)");
    const auto kickPath = p.blocks[0].lines[0].path;
    auto r2 = gen.run ("change la basse", p.blocks[0], p.bpm, 0);
    CHECK (r2.message.isNotEmpty(), "commande « change la basse » : " + r2.message);
    auto r3 = gen.run ("ajoute une nappe", p.blocks[0], p.bpm, 0);
    CHECK (! r3.changed, "rien à ajouter quand le rôle n'existe pas : " + r3.message);

    std::cout << "4. Moteur : mise au tempo et calage\n";
    LoopCache cache (lib.formats);
    // un bloc de test : uniquement le kick (1 mesure)
    Project t;
    t.bpm = 128;
    lib.findByPath (root.getChildFile ("Kick/Loop/ISR_Kick_Hard_130.wav").getFullPathName(), li);
    t.blocks[0].lines[0].setLoop (li);
    t.blocks[0].refreshAutoSteps();
    {
        Engine e (cache, true);
        e.setProject (t);
        e.prepareOffline (48000);
        juce::AudioBuffer<float> out;
        e.renderBlock (0, 2, out);
        const int beat = 22500;   // 60/128*48000
        CHECK (out.getNumSamples() == beat * 8, "2 cycles d'une mesure à 128 = " + juce::String (out.getNumSamples()) + " échantillons");
        int aligned = 0;
        for (int k = 0; k < 8; ++k)
            if (energy (out, k * beat, 800) > 10 * energy (out, k * beat - 900, 800) + 0.01f) ++aligned;
        CHECK (aligned == 8, "les 8 temps du kick tombent sur la grille (" + juce::String (aligned) + "/8)");
    }

    std::cout << "5. Séquenceur : redémarrage et silence\n";
    {
        auto t2 = t;
        auto& l = t2.blocks[0].lines[0];
        // cycle forcé à 4 mesures par une 2e ligne longue, muette
        lib.findByPath (root.getChildFile ("Noise/Loop/ISR_Noise_Grind_120.wav").getFullPathName(), li);
        t2.blocks[0].lines[1].setLoop (li);
        t2.blocks[0].lines[1].mute = true;
        t2.blocks[0].refreshAutoSteps();
        // kick : mesure 1, rien en mesure 2 (silence), mesure 3 avec redémarrage au pas 7
        l.steps.fill (false);
        l.steps[0] = true;
        l.steps[32] = true;
        l.steps[32 + 6] = true;
        l.stepsEdited = true;
        Engine e (cache, true);
        e.setProject (t2);
        e.prepareOffline (48000);
        juce::AudioBuffer<float> out;
        e.renderBlock (0, 1, out);
        const int bar = 90000, step = 5625;
        CHECK (out.getNumSamples() == bar * 4, "cycle de 4 mesures");
        CHECK (energy (out, bar + 100, bar - 200) < 1.0f, "mesure 2 silencieuse");
        CHECK (energy (out, 2 * bar + 6 * step, 600) > 10 * energy (out, 2 * bar + 6 * step - 700, 600), "redémarrage au pas 7 de la mesure 3");
    }

    std::cout << "6. Effets\n";
    for (auto& ft : fxTypes())
    {
        auto t3 = p;
        auto& ln = t3.blocks[0].lines[0];
        ln.fx[0].type = ft.id;
        ln.fx[0].params = ft.defaults;
        Engine e (cache, true);
        e.setProject (t3);
        e.prepareOffline (48000);
        juce::AudioBuffer<float> out;
        e.renderBlock (0, 1, out, 0);
        bool finite = true;
        for (int i = 0; i < out.getNumSamples(); i += 7) finite &= std::isfinite (out.getSample (0, i));
        CHECK (finite && out.getMagnitude (0, out.getNumSamples()) > 0.001f, ft.label + " : son valide");
    }

    {
        // Triple Drive : à drive 0 et mix 50 %, le sec et le traité doivent rester en phase
        auto fx = createEffect ("triple10");
        fx->prepare (48000, 512);
        const int n = 48000;
        std::vector<float> l ((size_t) n), r ((size_t) n);
        for (int i = 0; i < n; ++i) l[(size_t) i] = r[(size_t) i] = 0.05f * std::sin (2 * juce::MathConstants<float>::pi * 1000.0f * i / 48000.0f);
        std::array<float, kFxParams> prm { 0.0f, 1.0f, 0.0f, 0.5f };
        for (int i = 0; i < n; i += 512) fx->process (l.data() + i, r.data() + i, juce::jmin (512, n - i), prm, 128);
        double e = 0; for (int i = n / 2; i < n; ++i) e += l[(size_t) i] * l[(size_t) i];
        const double rms = std::sqrt (e / (n / 2)), ref = 0.05 / std::sqrt (2.0);
        CHECK (std::abs (rms / ref - 1.0) < 0.03, "Triple Drive : sec et traité en phase (rapport " + juce::String (rms / ref, 3) + ")");
    }

    std::cout << "7. Blocs et morceau\n";
    {
        auto s = p;                     // A = stack généré (4 mesures)
        s.blocks[1] = t.blocks[0];      // B = kick seul (1 mesure)
        s.song[0][0] = 0; s.song[0][1] = 1; s.song[0][2] = 0;
        s.song[1][0] = 1;               // B superposé à A dans la colonne 1
        CHECK (s.columnBars (0) == 4 && s.columnBars (1) == 1, "durée des colonnes : 4 puis 1");
        Engine e (cache, true);
        e.setProject (s);
        e.prepareOffline (48000);
        juce::AudioBuffer<float> out;
        e.renderSong (out);
        CHECK (out.getNumSamples() == 90000 * 9, "morceau A,B,A = 9 mesures");
        // la colonne 1 (B seul, 1 mesure) commence à la mesure 5
        CHECK (energy (out, 4 * 90000, 800) > 0.5f, "le bloc B joue au début de la colonne 2");
    }

    std::cout << "8. Exports\n";
    auto outDir = root.getSiblingFile ("emp_test_out");
    outDir.deleteRecursively();
    outDir.createDirectory();
    auto msg = Exporter::exportBlockWav (p, cache, 0, 1, outDir.getChildFile ("stack.wav"));
    CHECK (outDir.getChildFile ("stack.wav").getSize() > 100000, "WAV du bloc : " + msg);
    Exporter::templateFile().deleteFile();
    msg = Exporter::exportAbleton (p, cache, lib.dict, 0, outDir, "Test", {});
    auto stems = outDir.getChildFile ("Test Project/Samples/Processed/Empileur").findChildFiles (juce::File::findFiles, false, "*.wav");
    CHECK (stems.size() == filled, "une piste par ligne (" + juce::String (stems.size()) + ")");

    // modèle .als factice (structure Live) pour tester la fabrication du .als
    {
        auto tplXml = juce::String (R"XML(<?xml version="1.0" encoding="UTF-8"?>
<Ableton MajorVersion="5" MinorVersion="12.0_12049" Creator="Ableton Live 12.0">
<LiveSet><NextPointeeId Value="30"/><Tracks>
<AudioTrack Id="8"><Name><EffectiveName Value="1-Audio"/><UserName Value=""/></Name>
<DeviceChain><Mixer><Volume><Manual Value="1"/><AutomationTarget Id="12"><LockEnvelope Value="0"/></AutomationTarget></Volume></Mixer>
<MainSequencer><Sample><ArrangerAutomation><Events>
<AudioClip Id="0" Time="8"><Name Value="x"/><CurrentStart Value="8"/><CurrentEnd Value="12"/>
<Loop><LoopStart Value="0"/><LoopEnd Value="4"/><StartRelative Value="0"/><LoopOn Value="false"/><OutMarker Value="4"/><HiddenLoopStart Value="0"/><HiddenLoopEnd Value="4"/></Loop>
<IsWarped Value="false"/><WarpMarkers><WarpMarker Id="0" SecTime="0" BeatTime="0"/></WarpMarkers>
<SampleRef><FileRef><RelativePathType Value="1"/><RelativePath Value="a.wav"/><Path Value="C:/a.wav"/><Type Value="1"/><LivePackName Value=""/><LivePackId Value=""/><OriginalFileSize Value="1"/><OriginalCrc Value="1"/></FileRef><LastModDate Value="1"/><DefaultDuration Value="1"/><DefaultSampleRate Value="44100"/></SampleRef>
</AudioClip></Events></ArrangerAutomation></Sample></MainSequencer>
<ModulationTarget Id="13"/></DeviceChain></AudioTrack>
<ReturnTrack Id="2"><Name><EffectiveName Value="A-Reverb"/></Name></ReturnTrack>
</Tracks>
<MainTrack><DeviceChain><Mixer><Tempo><Manual Value="120"/><AutomationTarget Id="20"/></Tempo></Mixer></DeviceChain>
<AutomationEnvelopes><Envelopes><AutomationEnvelope Id="0"><EnvelopeTarget><PointeeId Value="20"/></EnvelopeTarget>
<Automation><Events><FloatEvent Id="1" Time="-63072000" Value="120"/></Events></Automation></AutomationEnvelope></Envelopes></AutomationEnvelopes>
</MainTrack></LiveSet></Ableton>)XML");
        juce::FileOutputStream fos (Exporter::templateFile());
        fos.setPosition (0); fos.truncate();
        juce::GZIPCompressorOutputStream gz (fos, 6, juce::GZIPCompressorOutputStream::windowBitsGZIP);
        gz << tplXml;
    }
    msg = Exporter::exportAbleton (p, cache, lib.dict, 0, outDir, "Test2", {});
    auto als = outDir.getChildFile ("Test2 Project/Test2.als");
    CHECK (als.existsAsFile(), ".als créé : " + msg);
    {
        juce::FileInputStream fis (als);
        juce::GZIPDecompressorInputStream gz (&fis, false, juce::GZIPDecompressorInputStream::gzipFormat);
        auto x = juce::XmlDocument::parse (gz.readEntireStreamAsString());
        auto* tracks = x->getChildByName ("LiveSet")->getChildByName ("Tracks");
        int audio = 0, returns = 0;
        for (auto* tr : tracks->getChildIterator()) { audio += tr->hasTagName ("AudioTrack"); returns += tr->hasTagName ("ReturnTrack"); }
        CHECK (audio == filled && returns == 1, "pistes audio dans le .als : " + juce::String (audio) + ", retour conservé");
        juce::StringArray ids;
        std::function<void (juce::XmlElement*)> walk = [&] (juce::XmlElement* e)
        {
            for (auto* c : e->getChildIterator())
            {
                if (c->getTagName().endsWith ("Target") && c->hasAttribute ("Id")) ids.add (c->getStringAttribute ("Id"));
                walk (c);
            }
        };
        walk (x.get());
        const int n = ids.size();
        ids.removeDuplicates (false);
        CHECK (ids.size() == n, "identifiants d'automation uniques (" + juce::String (n) + ")");
        auto s = x->toString();
        CHECK (s.contains ("Samples/Processed/Empileur/01_") && s.contains ("Value=\"128\""), "chemins relatifs et tempo 128 écrits");
    }
    Exporter::templateFile().deleteFile();

    std::cout << (failures == 0 ? "\nTOUT EST BON\n" : "\nECHECS : " + juce::String (failures).toStdString() + "\n");
    root.deleteRecursively();
    return failures == 0 ? 0 : 1;
}
