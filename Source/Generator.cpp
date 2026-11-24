#include "Generator.h"

namespace emp
{
static juce::StringArray words (const juce::String& text)
{
    juce::StringArray w;
    juce::String cur;
    for (auto c : text.toLowerCase())
    {
        if (juce::CharacterFunctions::isLetterOrDigit (c) || c == '-' || c == '#') cur << c;
        else { if (cur.isNotEmpty()) w.add (cur); cur.clear(); }
    }
    if (cur.isNotEmpty()) w.add (cur);
    return w;
}

Generator::Request Generator::parse (const juce::String& text) const
{
    Request r;
    const auto& dict = library.dict;
    auto w = words (text);
    auto low = " " + text.toLowerCase() + " ";

    for (int i = 0; i < w.size(); ++i)
    {
        const auto& t = w[i];
        // tempo : « 128 », « 128bpm », « à 100 bpm »
        auto num = t.endsWith ("bpm") ? t.dropLastCharacters (3) : t;
        if (num.containsOnly ("0123456789.") && num.isNotEmpty())
        {
            const double v = num.getDoubleValue();
            if (v >= 50 && v <= 220) { r.bpm = v; continue; }
        }
        // rôles (mot seul, ou deux mots : « grosse caisse », « hi hat »)
        auto role = dict.findRole (t);
        if (role.isEmpty() && i + 1 < w.size()) role = dict.findRole (t + " " + w[i + 1]);
        if (role.isNotEmpty()) { r.roles.add (role); continue; }
        // packs connus ou écrits en majuscules dans la demande
        if (dict.findPack (t) != nullptr) { r.packs.addIfNotAlreadyThere (t.toUpperCase()); continue; }
        // « dossier xxx »
        if ((t == "dossier" || t == "dossiers") && i + 1 < w.size())
        {
            r.words.addIfNotAlreadyThere (w[i + 1]);
            ++i;
        }
    }
    for (auto& s : dict.styles)
    {
        bool found = low.contains (" " + s.id + " ") || low.contains (" " + s.id + ",");
        for (auto& sw : s.words)
            found = found || low.contains (" " + sw + " ") || low.contains (" " + sw + ",") || low.contains (" " + sw + "-")
                          || low.contains ("-" + sw + " ");
        if (found) r.styles.addIfNotAlreadyThere (s.id);
    }
    // packs en majuscules dans le texte original (« ISR »)
    for (auto& tok : juce::StringArray::fromTokens (text, " ,;.", ""))
        if (tok.length() >= 2 && tok.length() <= 6 && tok == tok.toUpperCase() && tok.containsOnly ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")
            && ! tok.containsOnly ("0123456789"))
            r.packs.addIfNotAlreadyThere (tok);
    return r;
}

juce::StringArray Generator::filtersOf (const Request& r)
{
    juce::StringArray f;
    for (auto& s : r.styles) f.add ("style:" + s);
    for (auto& p : r.packs)  f.add ("pack:" + p);
    for (auto& w : r.words)  f.add ("mot:" + w);
    return f;
}

bool Generator::pick (const juce::String& role, const juce::StringArray& filters, double bpm,
                      const juce::String& avoidPath, LoopInfo& out)
{
    juce::StringArray styles, packs, wordsF;
    for (auto& f : filters)
    {
        if (f.startsWith ("style:")) styles.add (f.substring (6));
        else if (f.startsWith ("pack:")) packs.add (f.substring (5));
        else if (f.startsWith ("mot:")) wordsF.add (f.substring (4));
    }

    juce::Array<int> idx;
    juce::Array<int> score;
    for (int i = 0; i < loops.size(); ++i)
    {
        const auto& l = loops.getReference (i);
        if (! l.isLoop || l.role != role || l.path == avoidPath) continue;
        int s = 0;
        if (! styles.isEmpty())
        {
            int match = 0;
            for (auto& st : styles) if (l.styles.contains (st)) ++match;
            if (match > 0) s += 3 * match;
            else if (! l.styles.isEmpty()) s -= 2;     // pack d'un autre style : écarté en priorité
        }
        if (! packs.isEmpty())
            s += packs.contains (l.pack) ? 3 : -1;
        if (! wordsF.isEmpty())
        {
            const auto p = (l.relDir + " " + l.name).toLowerCase();
            for (auto& w : wordsF) s += p.contains (w) ? 2 : 0;
        }
        if (bpm > 0 && l.bpm > 0 && std::abs (l.bpm - bpm) / bpm < 0.15) s += 1;
        if (used.contains (l.path)) s -= 4;          // déjà dans le stack
        idx.add (i);
        score.add (s);
    }
    if (idx.isEmpty()) return false;

    int best = score[0];
    for (auto s : score) best = juce::jmax (best, s);
    juce::Array<int> pool;
    for (int i = 0; i < idx.size(); ++i) if (score[i] >= best) pool.add (idx[i]);
    if (pool.size() < 3)                                         // on élargit un peu le hasard
        for (int i = 0; i < idx.size(); ++i) if (score[i] == best - 1) pool.add (idx[i]);

    out = loops.getReference (pool[rng.nextInt (pool.size())]);
    return true;
}

bool Generator::swipeLine (BlockState& block, int line, double bpm)
{
    if (line < 0 || line >= kLines) return false;
    auto& ls = block.lines[(size_t) line];
    if (ls.isEmpty() || ls.role.isEmpty()) return false;
    loops = library.getLoops();
    used.clear();
    for (auto& o : block.lines) if (! o.isEmpty()) used.add (o.path);
    LoopInfo l;
    if (! pick (ls.role, ls.styles, bpm, ls.path, l)) return false;
    const int oldBars = ls.bars;
    const auto filters = ls.styles;
    ls.setLoop (l);
    ls.styles = filters;
    if (! ls.stepsEdited || ls.bars != oldBars) ls.stepsEdited = false;
    block.refreshAutoSteps();
    return true;
}

Generator::Result Generator::run (const juce::String& text, BlockState& block, double currentBpm, int selectedLine)
{
    Result res;
    auto low = text.toLowerCase().trim();
    if (low.isEmpty()) return res;

    loops = library.getLoops();
    if (loops.isEmpty())
    {
        res.message = T ("La bibliothèque est vide : choisis ton dossier de loops dans Réglages.");
        return res;
    }

    auto req = parse (text);
    res.bpm = req.bpm;
    const double bpm = req.bpm > 0 ? req.bpm : currentBpm;
    const auto filters = filtersOf (req);
    const auto& dict = library.dict;

    auto startsWithAny = [&low] (std::initializer_list<const char*> l)
    {
        for (auto* w : l) if (low.startsWith (T (w))) return true;
        return false;
    };

    juce::StringArray missing;
    int changed = 0;

    // ---- remplacer : « change la basse », « swipe tout », « autre kick »
    if (startsWithAny ({ "change", "remplace", "swipe", "autre", "nouveau", "nouvelle" })
        && (! req.roles.isEmpty() || low.contains ("tout") || selectedLine >= 0))
    {
        const bool all = low.contains ("tout") && req.roles.isEmpty();
        int hits = 0;
        for (int i = 0; i < kLines; ++i)
        {
            auto& ls = block.lines[(size_t) i];
            if (ls.isEmpty()) continue;
            const bool hit = all || req.roles.contains (ls.role) || (req.roles.isEmpty() && i == selectedLine);
            if (! hit) continue;
            ++hits;
            if (! filters.isEmpty()) ls.styles = filters;
            if (swipeLine (block, i, bpm)) ++changed;
        }
        res.changed = changed > 0;
        res.message = changed > 0 ? juce::String (changed) + T (" ligne(s) changée(s)")
                    : hits > 0    ? T ("Pas d'autre loop de ce type dans la bibliothèque")
                                  : T ("Aucune ligne de ce type dans le stack");
        return res;
    }

    // ---- enlever : « enlève le hi-hat »
    if (startsWithAny ({ "enlève", "enleve", "supprime", "retire", "vire" }))
    {
        for (auto& ls : block.lines)
            if (! ls.isEmpty() && req.roles.contains (ls.role)) { ls.clear(); ++changed; }
        block.refreshAutoSteps();
        res.changed = changed > 0;
        res.message = juce::String (changed) + T (" ligne(s) enlevée(s)");
        return res;
    }

    // ---- garder : « garde kick et basse » -> on retire tout le reste puis on recomplète
    if (startsWithAny ({ "garde", "garder" }) && ! req.roles.isEmpty())
    {
        for (int i = 0; i < kLines; ++i)
        {
            auto& ls = block.lines[(size_t) i];
            if (! ls.isEmpty() && ! req.roles.contains (ls.role))
                if (swipeLine (block, i, bpm)) ++changed;
        }
        res.changed = changed > 0;
        res.message = T ("Gardé : ") + req.roles.joinIntoString (", ") + T (" — le reste a été retiré au sort");
        return res;
    }

    // ---- ajouter : « ajoute une nappe »
    const bool add = startsWithAny ({ "ajoute", "rajoute", "plus de", "mets", "met " });
    juce::StringArray roles = req.roles;
    if (roles.isEmpty())
    {
        if (add) { res.message = T ("Quel instrument ajouter ?"); return res; }
        roles = dict.recipeFor (req.styles);
    }

    if (! add)
        for (auto& ls : block.lines) ls.clear();
    used.clear();
    for (auto& o : block.lines) if (! o.isEmpty()) used.add (o.path);

    for (auto& role : roles)
    {
        int slot = -1;
        for (int i = 0; i < kLines; ++i) if (block.lines[(size_t) i].isEmpty()) { slot = i; break; }
        if (slot < 0) break;
        LoopInfo l;
        if (! pick (role, filters, bpm, {}, l)) { missing.addIfNotAlreadyThere (dict.roleLabel (role)); continue; }
        auto& ls = block.lines[(size_t) slot];
        ls.clear();
        ls.setLoop (l);
        used.add (l.path);
        ls.styles = filters;
        ++changed;
    }
    block.refreshAutoSteps();

    res.changed = changed > 0;
    res.message = juce::String (changed) + (add ? T (" ligne(s) ajoutée(s)") : T (" lignes tirées"));
    if (! req.styles.isEmpty()) res.message << " (" << req.styles.joinIntoString (", ") << ")";
    if (! missing.isEmpty()) res.message << T (" — rien trouvé pour : ") << missing.joinIntoString (", ");
    return res;
}
}
