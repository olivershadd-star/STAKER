#include "Exporter.h"

namespace emp
{
bool Exporter::writeWav (const juce::AudioBuffer<float>& buf, double rate, const juce::File& f)
{
    f.getParentDirectory().createDirectory();
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
    if (os == nullptr) return false;
    auto opts = juce::AudioFormatWriterOptions().withSampleRate (rate).withNumChannels (2).withBitsPerSample (24);
    auto writer = wav.createWriterFor (os, opts);
    if (writer == nullptr) return false;
    return writer->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
}

static void softLimit (juce::AudioBuffer<float>& b)
{
    // sécurité contre les dépassements : on ne touche à rien sous 0 dBFS
    const float peak = b.getMagnitude (0, b.getNumSamples());
    if (peak > 0.999f) b.applyGain (0.999f / peak);
}

juce::String Exporter::exportBlockWav (const Project& p, LoopCache& cache, int block, int cycles, const juce::File& dest,
                                       std::function<void (double)> progress)
{
    if (p.blocks[(size_t) block].isEmpty()) return T ("Le bloc ") + blockLetter (block) + T (" est vide.");
    Engine e (cache, true);
    e.setProject (p);
    e.prepareOffline (kRate);
    if (progress) progress (0.5);
    juce::AudioBuffer<float> out;
    e.renderBlock (block, cycles, out);
    softLimit (out);
    if (! writeWav (out, kRate, dest)) return T ("Impossible d'écrire ") + dest.getFullPathName();
    return T ("WAV enregistré : ") + dest.getFullPathName();
}

juce::String Exporter::exportSongWav (const Project& p, LoopCache& cache, const juce::File& dest,
                                      std::function<void (double)> progress)
{
    if (p.songLength() == 0) return T ("La grille du morceau est vide.");
    Engine e (cache, true);
    e.setProject (p);
    e.prepareOffline (kRate);
    if (progress) progress (0.5);
    juce::AudioBuffer<float> out;
    e.renderSong (out);
    softLimit (out);
    if (! writeWav (out, kRate, dest)) return T ("Impossible d'écrire ") + dest.getFullPathName();
    return T ("Morceau enregistré : ") + dest.getFullPathName();
}

static juce::String safeName (juce::String s)
{
    s = s.replaceCharacters ("\\/:*?\"<>|", "_________").trim();
    return s.isEmpty() ? juce::String ("Stack") : s.substring (0, 60);
}

juce::String Exporter::exportAbleton (const Project& p, LoopCache& cache, const Dictionary& dict, int block,
                                      const juce::File& parentDir, const juce::String& rawName,
                                      std::function<void (double)> progress)
{
    const auto& b = p.blocks[(size_t) block];
    if (b.isEmpty()) return T ("Le bloc ") + blockLetter (block) + T (" est vide.");

    const auto name = safeName (rawName);
    auto projDir = parentDir.getChildFile (name + " Project");
    if (projDir.exists()) projDir = parentDir.getNonexistentChildFile (name + " Project", "", false);
    auto samplesDir = projDir.getChildFile ("Samples").getChildFile ("Processed").getChildFile ("Empileur");
    samplesDir.createDirectory();

    Engine e (cache, true);
    e.setProject (p);
    e.prepareOffline (kRate);

    juce::Array<std::pair<juce::String, juce::File>> tracks;
    int done = 0, total = 0;
    for (auto& l : b.lines) if (! l.isEmpty() && ! l.mute) ++total;

    for (int i = 0; i < kLines; ++i)
    {
        const auto& l = b.lines[(size_t) i];
        if (l.isEmpty() || l.mute) continue;
        juce::AudioBuffer<float> out;
        e.renderBlock (block, 1, out, i);
        softLimit (out);
        const auto label = juce::String (i + 1).paddedLeft ('0', 2) + " " + dict.roleLabel (l.role);
        auto f = samplesDir.getChildFile (safeName (juce::String (i + 1).paddedLeft ('0', 2) + "_" + dict.roleLabel (l.role) + "_" + l.name) + ".wav");
        if (! writeWav (out, kRate, f)) return T ("Impossible d'écrire ") + f.getFullPathName();
        tracks.add ({ label, f });
        if (progress) progress (++done / (double) juce::jmax (1, total + 1));
    }

    // un mix complet est utile aussi (et pour les IA musicales)
    {
        juce::AudioBuffer<float> mix;
        e.renderBlock (block, 1, mix);
        softLimit (mix);
        writeWav (mix, kRate, projDir.getChildFile (name + " - mix.wav"));
    }

    const double beats = b.cycleBars() * 4.0;
    auto tpl = templateFile();
    auto als = projDir.getChildFile (name + ".als");
    if (! tpl.existsAsFile())
    {
        projDir.getChildFile ("LISEZ-MOI.txt").replaceWithText (
            T ("Aucun modèle Ableton trouvé, donc pas de fichier .als.\n"
               "Les pistes rendues (avec effets et séquençage) sont dans Samples/Processed/Empileur.\n"
               "Tempo : ") + juce::String (p.bpm, 2) + " BPM.\n\n"
            + T ("Pour activer l'export .als : ouvre Live, fais un set vide avec UNE piste audio\n"
                 "contenant UN clip audio (n'importe quel son), enregistre-le, puis copie le .als ici :\n")
            + tpl.getFullPathName() + "\n");
        return T ("Pistes exportées dans ") + projDir.getFullPathName()
               + T ("\nPas de .als : il manque le modèle (voir LISEZ-MOI.txt dans le dossier).");
    }

    juce::String err;
    if (! writeAls (tpl, als, p.bpm, tracks, beats, err))
        return T ("Pistes exportées, mais le .als n'a pas pu être fabriqué : ") + err;
    if (progress) progress (1.0);
    return T ("Projet Ableton créé : ") + als.getFullPathName();
}

// =========================================================================== .als
static juce::XmlElement* findDeep (juce::XmlElement* e, const juce::String& tag)
{
    if (e == nullptr) return nullptr;
    if (e->hasTagName (tag)) return e;
    for (auto* c : e->getChildIterator())
        if (auto* r = findDeep (c, tag)) return r;
    return nullptr;
}

static void setVal (juce::XmlElement* parent, const juce::String& child, const juce::String& v)
{
    if (parent == nullptr) return;
    if (auto* c = parent->getChildByName (child)) c->setAttribute ("Value", v);
}

static void collectIds (juce::XmlElement* e, int& maxId)
{
    for (auto* c : e->getChildIterator())
    {
        if (c->hasAttribute ("Id") && (c->getTagName().endsWith ("Target") || c->hasTagName ("Pointee")))
            maxId = juce::jmax (maxId, c->getIntAttribute ("Id"));
        collectIds (c, maxId);
    }
}

static void renumber (juce::XmlElement* e, int& next)
{
    for (auto* c : e->getChildIterator())
    {
        if (c->hasAttribute ("Id") && (c->getTagName().endsWith ("Target") || c->hasTagName ("Pointee")))
            c->setAttribute ("Id", next++);
        renumber (c, next);
    }
}

static juce::String num (double v) { return juce::String (v, 6).trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); }

bool Exporter::writeAls (const juce::File& templateAls, const juce::File& out, double bpm,
                         const juce::Array<std::pair<juce::String, juce::File>>& tracks, double beats,
                         juce::String& error)
{
    // lecture (gzip)
    juce::String xmlText;
    {
        juce::FileInputStream fis (templateAls);
        if (! fis.openedOk()) { error = T ("modèle illisible"); return false; }
        juce::GZIPDecompressorInputStream gz (&fis, false, juce::GZIPDecompressorInputStream::gzipFormat);
        xmlText = gz.readEntireStreamAsString();
    }
    auto root = juce::XmlDocument::parse (xmlText);
    if (root == nullptr) { error = T ("modèle .als non reconnu"); return false; }
    auto* liveSet = root->getChildByName ("LiveSet");
    auto* tracksEl = liveSet != nullptr ? liveSet->getChildByName ("Tracks") : nullptr;
    if (tracksEl == nullptr) { error = T ("pas de pistes dans le modèle"); return false; }

    juce::XmlElement* tpl = nullptr;
    for (auto* t : tracksEl->getChildIterator())
        if (t->hasTagName ("AudioTrack") && findDeep (t, "AudioClip") != nullptr) { tpl = t; break; }
    if (tpl == nullptr) { error = T ("le modèle doit contenir une piste audio avec un clip"); return false; }

    std::unique_ptr<juce::XmlElement> model (new juce::XmlElement (*tpl));

    // on retire les pistes audio/MIDI/groupes du modèle (on garde les retours)
    int maxTrackId = 0;
    for (auto* t : tracksEl->getChildIterator()) maxTrackId = juce::jmax (maxTrackId, t->getIntAttribute ("Id"));
    for (int i = tracksEl->getNumChildElements(); --i >= 0;)
    {
        auto* t = tracksEl->getChildElement (i);
        if (t->hasTagName ("AudioTrack") || t->hasTagName ("MidiTrack") || t->hasTagName ("GroupTrack"))
            tracksEl->removeChildElement (t, true);
    }

    int nextId = 0;
    collectIds (root.get(), nextId);
    collectIds (model.get(), nextId);
    ++nextId;

    for (int i = 0; i < tracks.size(); ++i)
    {
        auto* t = new juce::XmlElement (*model);
        t->setAttribute ("Id", maxTrackId + 1 + i);
        renumber (t, nextId);

        if (auto* nm = t->getChildByName ("Name"))
        {
            setVal (nm, "EffectiveName", tracks[i].first);
            setVal (nm, "UserName", tracks[i].first);
        }

        const auto& f = tracks[i].second;
        double secs = 0, rate = 48000; juce::int64 len = 0;
        {
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatReader> r (wav.createReaderFor (f.createInputStream().release(), true));
            if (r != nullptr) { rate = r->sampleRate; len = r->lengthInSamples; secs = (double) len / rate; }
        }

        auto* clip = findDeep (t, "AudioClip");
        clip->setAttribute ("Time", "0");
        setVal (clip, "Name", f.getFileNameWithoutExtension());
        setVal (clip, "CurrentStart", "0");
        setVal (clip, "CurrentEnd", num (beats));
        setVal (clip, "IsWarped", "true");
        if (auto* loop = clip->getChildByName ("Loop"))
        {
            setVal (loop, "LoopStart", "0");
            setVal (loop, "LoopEnd", num (beats));
            setVal (loop, "StartRelative", "0");
            setVal (loop, "LoopOn", "true");
            setVal (loop, "OutMarker", num (beats));
            setVal (loop, "HiddenLoopStart", "0");
            setVal (loop, "HiddenLoopEnd", num (beats));
        }
        if (auto* wm = clip->getChildByName ("WarpMarkers"))
        {
            wm->deleteAllChildElements();
            auto* a = wm->createNewChildElement ("WarpMarker");
            a->setAttribute ("Id", 0); a->setAttribute ("SecTime", "0"); a->setAttribute ("BeatTime", "0");
            auto* b = wm->createNewChildElement ("WarpMarker");
            b->setAttribute ("Id", 1); b->setAttribute ("SecTime", num (secs)); b->setAttribute ("BeatTime", num (beats));
        }
        if (auto* sr = clip->getChildByName ("SampleRef"))
        {
            if (auto* fr = sr->getChildByName ("FileRef"))
            {
                setVal (fr, "RelativePathType", "3");
                setVal (fr, "RelativePath", "Samples/Processed/Empileur/" + f.getFileName());
                setVal (fr, "Path", f.getFullPathName().replaceCharacter ('\\', '/'));
                setVal (fr, "Type", "1");
                setVal (fr, "LivePackName", "");
                setVal (fr, "LivePackId", "");
                setVal (fr, "OriginalFileSize", juce::String (f.getSize()));
                setVal (fr, "OriginalCrc", "0");
            }
            setVal (sr, "LastModDate", juce::String (f.getLastModificationTime().toMilliseconds() / 1000));
            setVal (sr, "DefaultDuration", juce::String (len));
            setVal (sr, "DefaultSampleRate", juce::String ((int) rate));
        }
        tracksEl->addChildElement (t);
    }

    // tempo : valeur manuelle + automation de tempo éventuelle
    juce::XmlElement* master = liveSet->getChildByName ("MainTrack");
    if (master == nullptr) master = liveSet->getChildByName ("MasterTrack");
    if (auto* tempo = findDeep (master, "Tempo"))
    {
        setVal (tempo, "Manual", num (bpm));
        int targetId = -1;
        if (auto* at = tempo->getChildByName ("AutomationTarget")) targetId = at->getIntAttribute ("Id", -1);
        if (auto* envs = findDeep (master, "AutomationEnvelopes"))
            for (auto* env : envs->getChildByName ("Envelopes") != nullptr ? envs->getChildByName ("Envelopes")->getChildIterator()
                                                                           : envs->getChildIterator())
            {
                auto* pt = findDeep (env, "PointeeId");
                if (pt != nullptr && pt->getIntAttribute ("Value") == targetId)
                    if (auto* events = findDeep (env, "Events"))
                        for (auto* ev : events->getChildIterator())
                            if (ev->hasTagName ("FloatEvent")) ev->setAttribute ("Value", num (bpm));
            }
    }
    setVal (liveSet, "NextPointeeId", juce::String (nextId + 1));

    // écriture (gzip)
    out.deleteFile();
    {
        juce::FileOutputStream fos (out);
        if (! fos.openedOk()) { error = T ("impossible d'écrire le .als"); return false; }
        juce::GZIPCompressorOutputStream gz (fos, 6, juce::GZIPCompressorOutputStream::windowBitsGZIP);
        juce::XmlElement::TextFormat fmt;
        fmt.customEncoding = "UTF-8";
        gz << root->toString (fmt);
        gz.flush();
    }
    return true;
}
}
