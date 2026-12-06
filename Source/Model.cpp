#include "Model.h"
#include "Effects.h"

namespace emp
{
juce::String blockLetter (int index)
{
    return juce::String::charToString ((juce::juce_wchar) ('A' + juce::jlimit (0, 25, index)));
}

juce::String keyName (int semitone, bool minor)
{
    static const char* names[] = { "Do", "Do#", "Ré", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si" };
    if (semitone < 0) return T ("—");
    return juce::String (juce::CharPointer_UTF8 (names[semitone % 12])) + (minor ? " m" : "");
}

juce::File appDataDir()
{
    auto base = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("ANKS Labs");
    auto d = base.getChildFile ("Stacker");
    if (! d.isDirectory())
    {
        // reprise des réglages de l'ancienne version (nommée « Empileur »)
        auto old = base.getChildFile ("Empileur");
        if (old.isDirectory())
        {
            old.copyDirectoryTo (d);
            auto s = d.getChildFile ("session.empileur");
            if (s.existsAsFile()) s.moveFileTo (d.getChildFile ("session.stacker"));
        }
    }
    d.createDirectory();
    return d;
}

bool isPercussiveRole (const juce::String& r)
{
    return r == "kick" || r == "snare" || r == "clap" || r == "hihat" || r == "perc" || r == "drums";
}

bool LineState::useBeats() const
{
    return stretchMode == 1 || (stretchMode == 0 && isPercussiveRole (role));
}

juce::var readSetting (const juce::String& key)
{
    auto v = juce::JSON::parse (appDataDir().getChildFile ("reglages.json"));
    return v.isObject() ? v[juce::Identifier (key)] : juce::var();
}

void writeSetting (const juce::String& key, const juce::var& value)
{
    auto f = appDataDir().getChildFile ("reglages.json");
    auto v = juce::JSON::parse (f);
    if (! v.isObject()) v = juce::var (new juce::DynamicObject());
    v.getDynamicObject()->setProperty (juce::Identifier (key), value);
    f.replaceWithText (juce::JSON::toString (v));
}

// ---------------------------------------------------------------- LoopInfo
juce::var LoopInfo::toVar() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("path", path);
    o->setProperty ("name", name);
    o->setProperty ("dir", relDir);
    o->setProperty ("pack", pack);
    o->setProperty ("role", role);
    o->setProperty ("loop", isLoop);
    o->setProperty ("styles", styles.joinIntoString ("|"));
    o->setProperty ("bpm", bpm);
    o->setProperty ("bpmGuess", bpmGuessed);
    o->setProperty ("key", keySemitone);
    o->setProperty ("minor", keyMinor);
    o->setProperty ("bars", bars);
    o->setProperty ("sec", seconds);
    o->setProperty ("mod", modTime);
    return juce::var (o);
}

LoopInfo LoopInfo::fromVar (const juce::var& v)
{
    LoopInfo l;
    l.path = v["path"].toString();
    l.name = v["name"].toString();
    l.relDir = v["dir"].toString();
    l.pack = v["pack"].toString();
    l.role = v["role"].toString();
    l.isLoop = (bool) v["loop"];
    l.styles = juce::StringArray::fromTokens (v["styles"].toString(), "|", "");
    l.styles.removeEmptyStrings();
    l.bpm = (double) v["bpm"];
    l.bpmGuessed = (bool) v["bpmGuess"];
    l.keySemitone = (int) v["key"];
    l.keyMinor = (bool) v["minor"];
    l.bars = juce::jmax (1, (int) v["bars"]);
    l.seconds = (double) v["sec"];
    l.modTime = (juce::int64) v["mod"];
    return l;
}

// ---------------------------------------------------------------- LineState
void LineState::setLoop (const LoopInfo& l)
{
    path = l.path;
    name = l.name;
    role = l.role;
    pack = l.pack;
    bars = juce::jlimit (1, kMaxBars, l.bars);
    srcBpm = l.bpm;
    keySemitone = l.keySemitone;
    keyMinor = l.keyMinor;
}

void LineState::resetSteps (int cycleBars)
{
    steps.fill (StepData());
    const int cycleSteps = juce::jlimit (1, kMaxBars, cycleBars) * kStepsPerBar;
    const int loopSteps = juce::jmax (1, bars) * kStepsPerBar;
    for (int s = 0; s < cycleSteps; s += loopSteps)
        steps[(size_t) s].on = true;
    stepsEdited = false;
    patternBars = juce::jlimit (1, kMaxBars, cycleBars);
}

int LineState::deckStart16 (int deck) const
{
    const int len = juce::jmax (1, bars) * kStepsPerBar;
    const int v = deck == 0 ? deckA16 : (deckB16 < 0 ? len / 2 : deckB16);
    return ((v % len) + len) % len;
}

int LineState::activeFxCount() const
{
    int n = 0;
    for (auto& f : fx) if (f.type.isNotEmpty() && f.on) ++n;
    return n;
}

static juce::var fxToVar (const FxSlot& f)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("type", f.type);
    o->setProperty ("on", f.on);
    auto* p = new juce::DynamicObject();
    for (int i = 0; i < f.ids.size() && i < (int) f.values.size(); ++i)
        p->setProperty (juce::Identifier (f.ids[i]), f.values[(size_t) i]);
    o->setProperty ("p", juce::var (p));
    return juce::var (o);
}

static FxSlot fxFromVar (const juce::var& v)
{
    FxSlot f;
    f.type = v["type"].toString();
    f.on = v.hasProperty ("on") ? (bool) v["on"] : true;
    if (auto* a = v["p"].getArray())               // ancien format (versions 0.1 / 0.2)
        for (int i = 0; i < a->size(); ++i) { f.ids.add ("p" + juce::String (i)); f.values.push_back ((float) (double) a->getReference (i)); }
    else if (auto* o = v["p"].getDynamicObject())
        for (auto& kv : o->getProperties()) { f.ids.add (kv.name.toString()); f.values.push_back ((float) (double) kv.value); }
    conformSlot (f);
    return f;
}

juce::var LineState::toVar() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("path", path);
    o->setProperty ("name", name);
    o->setProperty ("role", role);
    o->setProperty ("pack", pack);
    o->setProperty ("styles", styles.joinIntoString ("|"));
    o->setProperty ("bars", bars);
    o->setProperty ("srcBpm", srcBpm);
    o->setProperty ("key", keySemitone);
    o->setProperty ("minor", keyMinor);
    o->setProperty ("vol", volDb);
    o->setProperty ("pan", pan);
    o->setProperty ("pitch", pitch);
    o->setProperty ("mute", mute);
    o->setProperty ("solo", solo);
    juce::String st;
    juce::Array<juce::var> jug;
    for (int i = 0; i < kMaxSteps; ++i)
    {
        const auto& s = steps[(size_t) i];
        st << (s.on ? '1' : '0');
        if (s.on && ! s.isPlain())
        {
            auto* j = new juce::DynamicObject();
            j->setProperty ("i", i); j->setProperty ("src", (int) s.src); j->setProperty ("pos", (int) s.pos16);
            j->setProperty ("rev", s.reverse); j->setProperty ("mv", (int) s.move); j->setProperty ("amt", s.amount);
            jug.add (juce::var (j));
        }
    }
    o->setProperty ("steps", st);
    o->setProperty ("jug", jug);
    o->setProperty ("deckA", deckA16);
    o->setProperty ("deckB", deckB16);
    o->setProperty ("edited", stepsEdited);
    o->setProperty ("patBars", patternBars);
    o->setProperty ("stretch", stretchMode);
    juce::Array<juce::var> fxa;
    for (auto& f : fx) fxa.add (fxToVar (f));
    o->setProperty ("fx", fxa);
    return juce::var (o);
}

LineState LineState::fromVar (const juce::var& v)
{
    LineState l;
    l.path = v["path"].toString();
    l.name = v["name"].toString();
    l.role = v["role"].toString();
    l.pack = v["pack"].toString();
    l.styles = juce::StringArray::fromTokens (v["styles"].toString(), "|", "");
    l.styles.removeEmptyStrings();
    l.bars = juce::jlimit (1, kMaxBars, (int) v["bars"]);
    l.srcBpm = (double) v["srcBpm"];
    l.keySemitone = v.hasProperty ("key") ? (int) v["key"] : -1;
    l.keyMinor = (bool) v["minor"];
    l.volDb = (float) (double) v["vol"];
    l.pan = (float) (double) v["pan"];
    l.pitch = (int) v["pitch"];
    l.mute = (bool) v["mute"];
    l.solo = (bool) v["solo"];
    auto st = v["steps"].toString();
    for (int i = 0; i < juce::jmin (kMaxSteps, st.length()); ++i)
        l.steps[(size_t) i].on = st[i] == '1';
    if (auto* jug = v["jug"].getArray())
        for (auto& j : *jug)
        {
            const int i = (int) j["i"];
            if (i < 0 || i >= kMaxSteps) continue;
            auto& s = l.steps[(size_t) i];
            s.src = (juce::uint8) juce::jlimit (0, 2, (int) j["src"]);
            s.pos16 = (juce::int16) juce::jlimit (0, kMaxSteps - 1, (int) j["pos"]);
            s.reverse = (bool) j["rev"];
            s.move = (juce::uint8) juce::jlimit (0, (int) StepData::NumMoves - 1, (int) j["mv"]);
            s.amount = juce::jlimit (0.0f, 1.0f, (float) (double) j["amt"]);
        }
    l.deckA16 = v.hasProperty ("deckA") ? (int) v["deckA"] : 0;
    l.deckB16 = v.hasProperty ("deckB") ? (int) v["deckB"] : -1;
    l.stepsEdited = (bool) v["edited"];
    l.patternBars = juce::jlimit (1, kMaxBars, (int) v["patBars"]);
    l.stretchMode = juce::jlimit (0, 2, (int) v["stretch"]);
    if (auto* a = v["fx"].getArray())
        for (int i = 0; i < juce::jmin (kFxSlots, a->size()); ++i)
            l.fx[(size_t) i] = fxFromVar (a->getReference (i));
    return l;
}

// ---------------------------------------------------------------- BlockState
int BlockState::cycleBars() const
{
    int c = 0;
    for (auto& l : lines)
        if (! l.isEmpty()) c = juce::jmax (c, l.bars);
    return juce::jlimit (1, kMaxBars, c == 0 ? 1 : c);
}

bool BlockState::isEmpty() const
{
    for (auto& l : lines) if (! l.isEmpty()) return false;
    return true;
}

void BlockState::refreshAutoSteps()
{
    const int c = cycleBars();
    for (auto& l : lines)
    {
        if (l.isEmpty()) continue;
        if (! l.stepsEdited)
        {
            l.resetSteps (c);
        }
        else if (c > l.patternBars)
        {
            // le cycle s'allonge : on recopie le motif déjà écrit
            const int src = l.patternBars * kStepsPerBar;
            for (int s = src; s < c * kStepsPerBar; ++s)
                l.steps[(size_t) s] = l.steps[(size_t) (s % src)];
            l.patternBars = c;
        }
        else
        {
            l.patternBars = c;
        }
    }
}

juce::var BlockState::toVar() const
{
    juce::Array<juce::var> a;
    for (auto& l : lines) a.add (l.toVar());
    return a;
}

BlockState BlockState::fromVar (const juce::var& v)
{
    BlockState b;
    if (auto* a = v.getArray())
        for (int i = 0; i < juce::jmin (kLines, a->size()); ++i)
            b.lines[(size_t) i] = LineState::fromVar (a->getReference (i));
    return b;
}

// ---------------------------------------------------------------- Project
Project::Project()
{
    for (auto& r : song) r.fill (-1);
}

int Project::songLength() const
{
    int last = -1;
    for (auto& r : song)
        for (int c = 0; c < kSongCols; ++c)
            if (r[(size_t) c] >= 0) last = juce::jmax (last, c);
    return last + 1;
}

int Project::columnBars (int col) const
{
    int d = 0;
    for (auto& r : song)
    {
        const int b = r[(size_t) col];
        if (b >= 0 && ! blocks[(size_t) b].isEmpty())
            d = juce::jmax (d, blocks[(size_t) b].cycleBars());
    }
    return d;
}

juce::var Project::toVar() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("app", "Stacker");
    o->setProperty ("version", 1);
    o->setProperty ("bpm", bpm);
    o->setProperty ("edit", editBlock);
    juce::Array<juce::var> bl;
    for (auto& b : blocks) bl.add (b.toVar());
    o->setProperty ("blocks", bl);
    juce::Array<juce::var> rows;
    for (auto& r : song)
    {
        juce::Array<juce::var> row;
        for (auto c : r) row.add (c);
        rows.add (row);
    }
    o->setProperty ("song", rows);
    return juce::var (o);
}

void Project::fromVar (const juce::var& v)
{
    *this = Project();
    bpm = juce::jlimit (40.0, 300.0, v.hasProperty ("bpm") ? (double) v["bpm"] : 128.0);
    editBlock = juce::jlimit (0, kBlocks - 1, (int) v["edit"]);
    if (auto* a = v["blocks"].getArray())
        for (int i = 0; i < juce::jmin (kBlocks, a->size()); ++i)
            blocks[(size_t) i] = BlockState::fromVar (a->getReference (i));
    if (auto* rows = v["song"].getArray())
        for (int r = 0; r < juce::jmin (kSongRows, rows->size()); ++r)
            if (auto* row = rows->getReference (r).getArray())
                for (int c = 0; c < juce::jmin (kSongCols, row->size()); ++c)
                    song[(size_t) r][(size_t) c] = juce::jlimit (-1, kBlocks - 1, (int) row->getReference (c));
}

bool Project::save (const juce::File& f) const
{
    return f.replaceWithText (juce::JSON::toString (toVar(), false));
}

bool Project::load (const juce::File& f)
{
    auto v = juce::JSON::parse (f);
    if (! v.isObject()) return false;
    fromVar (v);
    return true;
}
}
