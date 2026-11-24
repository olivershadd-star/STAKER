#include "Library.h"

namespace emp
{
// ============================================================================
//  Dictionnaire
// ============================================================================
juce::String Dictionary::defaultJson()
{
    return T (R"JSON({
  "_aide": "Dictionnaire de l'Empileur. Modifiable : ajoute des mots, des styles, tes préfixes de packs et tes recettes. Relance l'appli (ou Réglages > Recharger) après modification.",
  "roles": {
    "kick":  { "nom": "Kick",        "mots": ["kick","kicks","kik","kck","bd","bassdrum","grosse caisse"] },
    "snare": { "nom": "Snare",       "mots": ["snare","snares","snr","sd","caisse claire","rim","rimshot"] },
    "clap":  { "nom": "Clap",        "mots": ["clap","claps","clp"] },
    "hihat": { "nom": "Hi-hat",      "mots": ["hihat","hihats","hi-hat","hi hat","hat","hats","hh","cymbal","ride","shaker","openhat","closedhat"] },
    "perc":  { "nom": "Percussion",  "mots": ["perc","percs","percussion","percussions","tom","toms","metal","metallic"] },
    "drums": { "nom": "Batterie",    "mots": ["drum","drums","batterie","beat","beats","break","breaks","toploop","top","drumloop","groove"] },
    "basse": { "nom": "Basse",       "mots": ["bass","basse","basses","bassline","basslines","sub","303","acid"] },
    "synth": { "nom": "Synthé",      "mots": ["synth","synths","synthe","synthé","lead","leads","stab","stabs","arp","arps","chord","chords","keys","seq","sequence","pluck","melody"] },
    "nappe": { "nom": "Nappe",       "mots": ["pad","pads","nappe","nappes","strings","drone","drones"] },
    "atmo":  { "nom": "Atmosphère",  "mots": ["atmo","atmos","atmosphere","atmosphère","ambience","texture","textures","soundscape","field"] },
    "noise": { "nom": "Noise",       "mots": ["noise","noises","bruit","bruits","grind","static","harsh"] },
    "fx":    { "nom": "FX",          "mots": ["fx","sfx","riser","risers","impact","impacts","sweep","sweeps","uplifter","downlifter","transition"] },
    "voix":  { "nom": "Voix",        "mots": ["vocal","vocals","vox","voice","voix","chant","spoken"] }
  },
  "styles": {
    "techno-indus": ["indus","industrial","industriel","industrielle","techno-indus","technoindus","techno indus","ebm"],
    "techno":       ["techno","minimal","hypnotic","hypnotique","peaktime"],
    "hardcore":     ["hardcore","gabber","hardtek","tekno","schranz"],
    "electro":      ["electro","électro","electronica"],
    "dub":          ["dub","dubtechno","dub techno"],
    "ambient":      ["ambient","ambiant","calme","planant"],
    "idm":          ["idm","braindance"],
    "dark":         ["dark","sombre","noir","horror"],
    "house":        ["house","deep house"],
    "breaks":       ["breakbeat","jungle","dnb","drum and bass"]
  },
  "packs": {
    "ISR": { "nom": "Industrial Strange Record", "styles": ["techno-indus","hardcore"] }
  },
  "recettes": {
    "defaut":       ["kick","snare","hihat","perc","basse","synth","atmo"],
    "techno-indus": ["kick","perc","hihat","basse","noise","atmo","perc"],
    "techno":       ["kick","hihat","perc","basse","synth","atmo"],
    "hardcore":     ["kick","snare","hihat","basse","noise","synth"],
    "electro":      ["kick","snare","hihat","basse","synth","perc"],
    "dub":          ["kick","snare","hihat","basse","nappe","fx"],
    "ambient":      ["nappe","atmo","synth","noise","perc"],
    "idm":          ["drums","basse","synth","nappe","noise"]
  }
})JSON");
}

static juce::StringArray toStrings (const juce::var& v)
{
    juce::StringArray s;
    if (auto* a = v.getArray())
        for (auto& x : *a) s.add (x.toString().toLowerCase().trim());
    return s;
}

void Dictionary::loadOrCreate()
{
    auto f = file();
    if (! f.existsAsFile())
        f.replaceWithText (defaultJson());

    auto v = juce::JSON::parse (f);
    if (! v.isObject())
        v = juce::JSON::parse (defaultJson());   // fichier abîmé : valeurs par défaut

    roles.clear(); styles.clear(); packs.clear(); recipes.clear();

    if (auto* o = v["roles"].getDynamicObject())
        for (auto& p : o->getProperties())
            roles.add ({ p.name.toString(), p.value["nom"].toString(), toStrings (p.value["mots"]) });

    if (auto* o = v["styles"].getDynamicObject())
        for (auto& p : o->getProperties())
            styles.add ({ p.name.toString(), toStrings (p.value) });

    if (auto* o = v["packs"].getDynamicObject())
        for (auto& p : o->getProperties())
            packs.add ({ p.name.toString().toUpperCase(), p.value["nom"].toString(), toStrings (p.value["styles"]) });

    if (auto* o = v["recettes"].getDynamicObject())
        for (auto& p : o->getProperties())
            recipes[p.name.toString()] = toStrings (p.value);
}

juce::String Dictionary::roleLabel (const juce::String& id) const
{
    for (auto& r : roles) if (r.id == id) return r.label;
    return id.isEmpty() ? juce::String ("Autre") : id;
}

juce::String Dictionary::findRole (const juce::String& token) const
{
    auto t = token.toLowerCase().trim();
    if (t.isEmpty()) return {};
    for (auto& r : roles)
        for (auto& w : r.words)
            if (t == w) return r.id;
    return {};
}

static bool containsWord (const juce::String& text, const juce::String& word)
{
    // recherche d'un mot entier (ou d'une expression) dans un texte en minuscules
    int from = 0;
    for (;;)
    {
        const int i = text.indexOf (from, word);
        if (i < 0) return false;
        const bool startOk = i == 0 || ! juce::CharacterFunctions::isLetterOrDigit (text[i - 1]);
        const int e = i + word.length();
        const bool endOk = e >= text.length() || ! juce::CharacterFunctions::isLetterOrDigit (text[e]);
        if (startOk && endOk) return true;
        from = i + 1;
    }
}

juce::String Dictionary::findStyle (const juce::String& text) const
{
    auto t = text.toLowerCase();
    for (auto& s : styles)
    {
        if (containsWord (t, s.id)) return s.id;
        for (auto& w : s.words)
            if (containsWord (t, w)) return s.id;
    }
    return {};
}

const Dictionary::Pack* Dictionary::findPack (const juce::String& prefix) const
{
    auto p = prefix.toUpperCase();
    for (auto& k : packs) if (k.prefix == p) return &k;
    return nullptr;
}

juce::StringArray Dictionary::recipeFor (const juce::StringArray& styleIds) const
{
    for (auto& s : styleIds)
    {
        auto it = recipes.find (s);
        if (it != recipes.end()) return it->second;
    }
    auto d = recipes.find ("defaut");
    if (d != recipes.end()) return d->second;
    return { "kick", "snare", "hihat", "perc", "basse", "synth", "atmo" };
}

// ============================================================================
//  Analyse des noms de fichiers
// ============================================================================
static juce::StringArray tokenise (const juce::String& s)
{
    juce::StringArray t;
    juce::String cur;
    for (auto c : s)
    {
        if (juce::CharacterFunctions::isLetterOrDigit (c) || c == '#')
            cur << c;
        else
        {
            if (cur.isNotEmpty()) t.add (cur);
            cur.clear();
        }
    }
    if (cur.isNotEmpty()) t.add (cur);
    return t;
}

static int noteIndex (const juce::String& n)
{
    auto l = n.toLowerCase();
    if (l == "c" || l == "do") return 0;
    if (l == "d" || l == "re" || l == juce::String (juce::CharPointer_UTF8 ("ré"))) return 2;
    if (l == "e" || l == "mi") return 4;
    if (l == "f" || l == "fa") return 5;
    if (l == "g" || l == "sol") return 7;
    if (l == "a" || l == "la") return 9;
    if (l == "b" || l == "si") return 11;
    return -1;
}

// Essaie de lire une tonalité dans un mot : "Fm", "C#min", "Abmaj", "Fa#m", "Dom"…
static bool parseKeyToken (const juce::String& tok, bool strictAlone, int& key, bool& minor)
{
    static const char* notes[] = { "sol", "do", "re", "ré", "mi", "fa", "la", "si", "c", "d", "e", "f", "g", "a", "b" };
    auto low = tok.toLowerCase();
    for (auto* nRaw : notes)
    {
        const auto n = juce::String::fromUTF8 (nRaw);
        if (! low.startsWith (n)) continue;
        auto rest = low.substring (n.length());
        int acc = 0;
        if (rest.startsWith ("#") || rest.startsWith ("sharp")) { acc = 1; rest = rest.startsWith ("#") ? rest.substring (1) : rest.substring (5); }
        else if (rest.startsWith ("flat")) { acc = -1; rest = rest.substring (4); }
        else if (rest.startsWith ("b") && n.length() == 1 && rest != "b") { acc = -1; rest = rest.substring (1); }
        else if (rest == "b" && n.length() == 1) { acc = -1; rest = {}; }
        else if (rest.startsWith ("s") && n.length() == 1 && rest.length() <= 4 && rest != "sus") { acc = 1; rest = rest.substring (1); }

        bool isMinor = false, hasQuality = false;
        if (rest == "m" || rest == "min" || rest == "minor" || rest == "mineur") { isMinor = true; hasQuality = true; }
        else if (rest == "maj" || rest == "major" || rest == "majeur") { hasQuality = true; }
        else if (rest.isNotEmpty()) continue;

        // "Fm" (tok d'origine "Fm") : le M majuscule de "FM" signifie majeur
        if (tok.length() == 2 && tok[1] == 'M') isMinor = false;

        const bool frenchName = n.length() > 1;
        if (! hasQuality && acc == 0 && ! frenchName && strictAlone) continue;
        if (frenchName && ! juce::CharacterFunctions::isUpperCase (tok[0]) && ! hasQuality) continue;

        const int idx = noteIndex (n);
        if (idx < 0) continue;
        key = (idx + acc + 12) % 12;
        minor = isMinor;
        return true;
    }
    return false;
}

void Library::parseName (const juce::String& fileName, double& bpm, int& key, bool& minor)
{
    bpm = 0; key = -1; minor = false;
    auto toks = tokenise (fileName);
    int bpmTok = -1;

    for (int i = 0; i < toks.size(); ++i)
    {
        auto t = toks[i].toLowerCase();
        double v = 0;
        if (t.endsWith ("bpm") && t.length() > 3)       v = t.dropLastCharacters (3).getDoubleValue();
        else if (t.startsWith ("bpm") && t.length() > 3) v = t.substring (3).getDoubleValue();
        else if (t.containsOnly ("0123456789") && i + 1 < toks.size() && toks[i + 1].toLowerCase() == "bpm") v = t.getDoubleValue();
        if (v >= 50 && v <= 220) { bpm = v; bpmTok = i; break; }
    }
    if (bpm == 0)
    {
        for (int i = toks.size(); --i >= 0;)        // dernier nombre plausible
        {
            auto t = toks[i];
            if (t.containsOnly ("0123456789") && t.length() >= 2 && t.length() <= 3)
            {
                const double v = t.getDoubleValue();
                if (v >= 60 && v <= 200) { bpm = v; bpmTok = i; break; }
            }
        }
    }

    for (int i = 0; i < toks.size(); ++i)
    {
        if (i == bpmTok) continue;
        const bool nextToBpm = bpmTok >= 0 && std::abs (i - bpmTok) == 1;
        if (parseKeyToken (toks[i], ! nextToBpm, key, minor))
            return;
    }
}

int Library::estimateBars (double seconds, double& bpm, bool& guessed)
{
    guessed = false;
    if (seconds <= 0) return 1;
    if (bpm > 0)
    {
        const double bars = seconds * bpm / 60.0 / 4.0;
        int best = 1;
        for (int b : { 1, 2, 4, 8 })
            if (std::abs (bars - b) < std::abs (bars - best)) best = b;
        return best;
    }
    // BPM inconnu : on cherche 1, 2, 4 ou 8 mesures qui donnent un tempo plausible
    int best = 1; double bestScore = 1e9;
    for (int b : { 1, 2, 4, 8 })
    {
        const double t = b * 4.0 * 60.0 / seconds;
        if (t < 70 || t > 180) continue;
        const double score = std::abs (t - 125.0);
        if (score < bestScore) { bestScore = score; best = b; bpm = t; }
    }
    if (bestScore > 1e8) bpm = best * 4.0 * 60.0 / seconds;
    guessed = true;
    return best;
}

// ============================================================================
//  Library
// ============================================================================
Library::Library() : juce::Thread ("Scan bibliotheque")
{
    formats.registerBasicFormats();
    dict.loadOrCreate();
    auto settings = juce::JSON::parse (appDataDir().getChildFile ("reglages.json"));
    root = juce::File (settings["bibliotheque"].toString());
    loadCache();
    if (root.isDirectory()) rescan();      // met l'index à jour (les fichiers déjà connus ne sont pas relus)
}

Library::~Library()
{
    stopThread (4000);
}

void Library::setRoot (const juce::File& dir)
{
    root = dir;
    auto f = appDataDir().getChildFile ("reglages.json");
    auto v = juce::JSON::parse (f);
    if (! v.isObject()) v = juce::var (new juce::DynamicObject());
    v.getDynamicObject()->setProperty ("bibliotheque", dir.getFullPathName());
    f.replaceWithText (juce::JSON::toString (v));
    rescan();
}

void Library::rescan()
{
    if (! root.isDirectory()) return;
    stopThread (4000);
    startThread (juce::Thread::Priority::low);
}

juce::Array<LoopInfo> Library::getLoops() const
{
    const juce::ScopedLock sl (lock);
    return loops;
}

int Library::size() const
{
    const juce::ScopedLock sl (lock);
    return loops.size();
}

bool Library::findByPath (const juce::String& path, LoopInfo& out) const
{
    const juce::ScopedLock sl (lock);
    auto it = pathIndex.find (path);
    if (it == pathIndex.end()) return false;
    out = loops.getReference (it->second);
    return true;
}

LoopInfo Library::analyse (const juce::File& f, const juce::File& base, juce::AudioFormatManager& fm,
                           const std::map<juce::String, LoopInfo>& previous) const
{
    const auto mod = f.getLastModificationTime().toMilliseconds();
    auto prev = previous.find (f.getFullPathName());
    LoopInfo l;
    bool haveAudio = false;
    if (prev != previous.end() && prev->second.modTime == mod)
    {
        l = prev->second;           // déjà analysé : on garde la durée
        haveAudio = true;
    }

    l.path = f.getFullPathName();
    l.name = f.getFileNameWithoutExtension();
    l.relDir = f.getParentDirectory().getRelativePathFrom (base).replaceCharacter ('\\', '/');
    if (l.relDir == ".") l.relDir = {};
    l.modTime = mod;

    if (! haveAudio)
    {
        if (auto r = std::unique_ptr<juce::AudioFormatReader> (fm.createReaderFor (f)))
            l.seconds = r->sampleRate > 0 ? (double) r->lengthInSamples / r->sampleRate : 0;
    }

    // Rôle : d'abord les dossiers (du plus haut au plus bas), puis le nom
    l.role = {};
    auto dirs = juce::StringArray::fromTokens (l.relDir, "/", "");
    for (auto& d : dirs)
    {
        auto r = dict.findRole (d);
        if (r.isEmpty())
            for (auto& t : tokenise (d))
                if ((r = dict.findRole (t)).isNotEmpty()) break;
        if (r.isNotEmpty()) { l.role = r; break; }
    }
    if (l.role.isEmpty())
        for (auto& t : tokenise (l.name))
            if ((l.role = dict.findRole (t)).isNotEmpty()) break;

    // Loop ou one-shot
    auto lowDir = l.relDir.toLowerCase();
    const bool oneShotDir = lowDir.contains ("one shot") || lowDir.contains ("oneshot") || lowDir.contains ("one-shot")
                            || lowDir.contains ("one_shot") || l.name.toLowerCase().contains ("oneshot")
                            || l.name.toLowerCase().contains ("one shot") || l.name.toLowerCase().contains ("one_shot");
    l.isLoop = ! oneShotDir;
    if (! lowDir.contains ("loop") && ! oneShotDir && l.seconds > 0 && l.seconds < 0.9)
        l.isLoop = false;

    // Pack (préfixe) et styles
    auto toks = tokenise (l.name);
    l.pack = toks.size() > 1 && toks[0].length() <= 6 && toks[0].containsOnly ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789")
                 ? toks[0].toUpperCase() : juce::String();
    l.styles.clear();
    if (auto* p = dict.findPack (l.pack))
        l.styles.addArray (p->styles);
    auto st = dict.findStyle (l.relDir + " " + l.name);
    if (st.isNotEmpty()) l.styles.addIfNotAlreadyThere (st);

    // BPM, tonalité, mesures
    double bpm = 0; int key = -1; bool minor = false;
    parseName (l.name, bpm, key, minor);
    l.keySemitone = key;
    l.keyMinor = minor;
    if (l.isLoop)
    {
        bool guessed = false;
        l.bars = estimateBars (l.seconds, bpm, guessed);
        l.bpm = bpm;
        l.bpmGuessed = guessed;
    }
    else
    {
        l.bars = 1;
        l.bpm = 0;
    }
    return l;
}

void Library::run()
{
    scanProgress = 0.0f;
    std::map<juce::String, LoopInfo> previous;
    {
        const juce::ScopedLock sl (lock);
        for (auto& l : loops) previous[l.path] = l;
    }

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();

    juce::Array<juce::File> files;
    for (auto entry : juce::RangedDirectoryIterator (root, true, "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3", juce::File::findFiles))
    {
        if (threadShouldExit()) return;
        files.add (entry.getFile());
    }

    juce::Array<LoopInfo> result;
    for (int i = 0; i < files.size(); ++i)
    {
        if (threadShouldExit()) return;
        result.add (analyse (files[i], root, fm, previous));
        if ((i & 63) == 0)
        {
            scanProgress = (float) i / (float) juce::jmax (1, files.size());
            sendChangeMessage();
        }
    }

    {
        const juce::ScopedLock sl (lock);
        loops = std::move (result);
        pathIndex.clear();
        for (int i = 0; i < loops.size(); ++i) pathIndex[loops.getReference (i).path] = i;
    }
    saveCache();
    scanProgress = 1.0f;
    sendChangeMessage();
}

void Library::loadCache()
{
    auto v = juce::JSON::parse (appDataDir().getChildFile ("index.json"));
    if (v["racine"].toString() != root.getFullPathName()) return;
    const juce::ScopedLock sl (lock);
    loops.clear();
    pathIndex.clear();
    if (auto* a = v["loops"].getArray())
        for (auto& x : *a)
        {
            pathIndex[x["path"].toString()] = loops.size();
            loops.add (LoopInfo::fromVar (x));
        }
}

void Library::saveCache()
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("racine", root.getFullPathName());
    juce::Array<juce::var> a;
    {
        const juce::ScopedLock sl (lock);
        for (auto& l : loops) a.add (l.toVar());
    }
    o->setProperty ("loops", a);
    appDataDir().getChildFile ("index.json").replaceWithText (juce::JSON::toString (juce::var (o), true));
}
}
