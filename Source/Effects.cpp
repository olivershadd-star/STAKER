#include "Effects.h"

namespace emp
{
static float expMap (float v, float lo, float hi) { return lo * std::pow (hi / lo, juce::jlimit (0.0f, 1.0f, v)); }
static float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
static float at (const std::vector<float>& p, size_t i, float def = 0.5f) { return i < p.size() ? p[i] : def; }

static const int kDelaySteps[] = { 1, 2, 3, 4, 6, 8 };
static const char* kDelayLabels[] = { "1/16", "1/8", "3/16", "1/4", "3/8", "1/2" };

int FxType::indexOf (const juce::String& paramId) const
{
    for (size_t i = 0; i < params.size(); ++i) if (params[i].id == paramId) return (int) i;
    return -1;
}

// ----------------------------------------------------------------- effets propres à Stacker
static FxParam knob (const juce::String& id, const juce::String& name, float def, std::function<juce::String (float)> text)
{
    FxParam p; p.id = id; p.name = name; p.def = def; p.text = std::move (text); return p;
}

static std::vector<FxType> builtinTypes()
{
    auto pct = [] (float v) { return juce::String (juce::roundToInt (v * 100)) + " %"; };
    std::vector<FxType> t;
    t.push_back ({ "comp", T ("Compresseur"), "Stacker", {
        knob ("p0", "Seuil", 0.6f, [] (float v) { return juce::String (-40.0f + v * 40.0f, 1) + " dB"; }),
        knob ("p1", "Ratio", 0.3f, [] (float v) { return juce::String (1.0f + v * 19.0f, 1) + ":1"; }),
        knob ("p2", "Release", 0.3f, [] (float v) { return juce::String (juce::roundToInt (20 + v * 480)) + " ms"; }),
        knob ("p3", "Gain", 0.2f, [] (float v) { return "+" + juce::String (v * 24.0f, 1) + " dB"; }) } });
    t.push_back ({ "punch", T ("Punch"), "Stacker", {
        knob ("p0", "Attaque", 0.7f, [] (float v) { return (v >= 0.5f ? "+" : "") + juce::String (juce::roundToInt ((v - 0.5f) * 200)) + " %"; }),
        knob ("p1", "Sustain", 0.5f, [] (float v) { return (v >= 0.5f ? "+" : "") + juce::String (juce::roundToInt ((v - 0.5f) * 200)) + " %"; }),
        knob ("p2", "Gain", 0.5f, [] (float v) { return juce::String ((v - 0.5f) * 24.0f, 1) + " dB"; }) } });
    t.push_back ({ "delay", T ("Delay synchro"), "Stacker", {
        knob ("p0", "Temps", 0.6f, [] (float v) { return juce::String (kDelayLabels[juce::jlimit (0, 5, (int) (v * 5.999f))]); }),
        knob ("p1", "Feedback", 0.4f, pct),
        knob ("p2", "Mix", 0.3f, pct),
        knob ("p3", "Filtre", 0.6f, [] (float v) { auto hz = expMap (v, 300.0f, 18000.0f); return hz >= 1000 ? juce::String (hz / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz"; }) } });
    return t;
}

const std::vector<FxType>& fxTypes()
{
    static const std::vector<FxType> types = []
    {
        std::vector<FxType> t;
        addAnksTypes (t);
        t.push_back (fragmentType());
        std::stable_sort (t.begin(), t.end(), [] (const FxType& a, const FxType& b) { return a.label < b.label; });
        for (auto& b : builtinTypes()) t.push_back (b);
        return t;
    }();
    return types;
}

const FxType* findFxType (const juce::String& id)
{
    for (auto& t : fxTypes()) if (t.id == id) return &t;
    return nullptr;
}

juce::String fxParamText (const FxType& t, int i, float v)
{
    if (i < 0 || i >= (int) t.params.size()) return {};
    const auto& p = t.params[(size_t) i];
    if (p.kind == FxParam::Toggle) return v > 0.5f ? "On" : "Off";
    if (p.kind == FxParam::Choice && ! p.choices.isEmpty())
        return p.choices[juce::jlimit (0, p.choices.size() - 1, juce::roundToInt (v * (p.choices.size() - 1)))];
    if (p.text) return p.text (v);
    return juce::String (juce::roundToInt (v * 100)) + " %";
}

// ----------------------------------------------------------------- emplacements
static juce::String legacyType (const juce::String& id)
{
    // effets des versions 0.1 / 0.2, remplacés par ceux de la suite ANKS
    if (id == "filtre")   return "anks:Filter";
    if (id == "triple10") return "anks:TripleDrive";
    if (id == "crush")    return "anks:Crush";
    if (id == "vco")      return "anks:Ring";
    if (id == "plieur")   return "anks:TripleFold";
    return id;
}

void setSlotType (FxSlot& slot, const juce::String& typeId)
{
    slot = FxSlot();
    if (auto* t = findFxType (typeId))
    {
        slot.type = t->id;
        for (auto& p : t->params) { slot.ids.add (p.id); slot.values.push_back (p.def); }
    }
}

void conformSlot (FxSlot& slot)
{
    if (slot.type.isEmpty()) { slot.ids.clear(); slot.values.clear(); return; }
    const auto mapped = legacyType (slot.type);
    if (mapped != slot.type) { const bool on = slot.on; setSlotType (slot, mapped); slot.on = on; return; }
    auto* t = findFxType (slot.type);
    if (t == nullptr) { slot = FxSlot(); return; }
    std::vector<float> values;
    juce::StringArray ids;
    for (auto& p : t->params)
    {
        const int k = slot.ids.indexOf (p.id);
        values.push_back (k >= 0 && k < (int) slot.values.size() ? juce::jlimit (0.0f, 1.0f, slot.values[(size_t) k]) : p.def);
        ids.add (p.id);
    }
    slot.values = std::move (values);
    slot.ids = ids;
}

// ----------------------------------------------------------------- Compresseur
class CompFx : public Effect
{
public:
    void prepare (double sr, int) override { rate = (float) sr; env = 0; }
    void reset() override { env = 0; }
    void process (float* L, float* R, int n, const std::vector<float>& p, const FxTransport&) override
    {
        const float thr = -40.0f + at (p, 0) * 40.0f;
        const float ratio = 1.0f + at (p, 1) * 19.0f;
        const float att = std::exp (-1.0f / (0.003f * rate));
        const float rel = std::exp (-1.0f / ((0.02f + at (p, 2) * 0.48f) * rate));
        const float makeup = dbToGain (at (p, 3) * 24.0f);
        for (int i = 0; i < n; ++i)
        {
            const float lvl = juce::jmax (std::abs (L[i]), std::abs (R[i]));
            env = lvl > env ? att * env + (1 - att) * lvl : rel * env + (1 - rel) * lvl;
            const float over = juce::Decibels::gainToDecibels (env, -100.0f) - thr;
            const float g = over > 0 ? dbToGain (-over * (1.0f - 1.0f / ratio)) : 1.0f;
            L[i] *= g * makeup;
            R[i] *= g * makeup;
        }
    }
private:
    float rate = 48000, env = 0;
};

// ----------------------------------------------------------------- Punch (attaque / sustain)
class PunchFx : public Effect
{
public:
    void prepare (double sr, int) override { rate = (float) sr; reset(); }
    void reset() override { fast = slow = lng = 1e-4f; }
    void process (float* L, float* R, int n, const std::vector<float>& p, const FxTransport&) override
    {
        auto coef = [this] (float ms) { return std::exp (-1.0f / (ms * 0.001f * rate)); };
        const float fa = coef (0.5f), fr = coef (30.0f), sa = coef (15.0f), srl = coef (30.0f), la = coef (5.0f), lr = coef (400.0f);
        const float atk = (at (p, 0) - 0.5f) * 2.0f, sus = (at (p, 1) - 0.5f) * 2.0f;
        const float out = dbToGain ((at (p, 2) - 0.5f) * 24.0f);
        for (int i = 0; i < n; ++i)
        {
            const float x = juce::jmax (std::abs (L[i]), std::abs (R[i])) + 1e-5f;
            fast = x > fast ? fa * fast + (1 - fa) * x : fr * fast + (1 - fr) * x;
            slow = x > slow ? sa * slow + (1 - sa) * x : srl * slow + (1 - srl) * x;
            lng  = x > lng  ? la * lng  + (1 - la) * x : lr * lng  + (1 - lr) * x;
            const float g = juce::jlimit (0.0f, 8.0f, std::pow (fast / slow, atk * 2.0f) * std::pow (lng / fast, sus * 1.5f)) * out;
            L[i] *= g;
            R[i] *= g;
        }
    }
private:
    float rate = 48000, fast = 1e-4f, slow = 1e-4f, lng = 1e-4f;
};

// ----------------------------------------------------------------- Delay synchro
class DelayFx : public Effect
{
public:
    void prepare (double sr, int) override
    {
        rate = (float) sr;
        buf.setSize (2, (int) (sr * 4.5));
        reset();
    }
    void reset() override { buf.clear(); w = 0; lp[0] = lp[1] = 0; }
    void process (float* L, float* R, int n, const std::vector<float>& p, const FxTransport& t) override
    {
        const int steps = kDelaySteps[juce::jlimit (0, 5, (int) (at (p, 0) * 5.999f))];
        const int size = buf.getNumSamples();
        const int d = juce::jlimit (1, size - 1, (int) (steps * rate * 60.0 / juce::jmax (40.0, t.bpm) / 4.0));
        const float fb = at (p, 1) * 0.92f, mix = at (p, 2);
        const float a = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * expMap (at (p, 3), 300.0f, 18000.0f) / rate);
        float* ch[2] = { L, R };
        for (int i = 0; i < n; ++i)
        {
            int r = w - d; if (r < 0) r += size;
            for (int c = 0; c < 2; ++c)
            {
                auto* b = buf.getWritePointer (c);
                const float delayed = b[r];
                lp[c] += a * (delayed - lp[c]);
                b[w] = ch[c][i] + lp[c] * fb;
                ch[c][i] += delayed * mix;
            }
            if (++w >= size) w = 0;
        }
    }
private:
    juce::AudioBuffer<float> buf;
    float rate = 48000, lp[2] {};
    int w = 0;
};

std::unique_ptr<Effect> createEffect (const juce::String& id)
{
    if (id.startsWith ("anks:")) return createAnksEffect (id);
    if (id == "fragment") return createFragmentEffect();
    if (id == "comp")     return std::make_unique<CompFx>();
    if (id == "punch")    return std::make_unique<PunchFx>();
    if (id == "delay")    return std::make_unique<DelayFx>();
    return {};
}
}
