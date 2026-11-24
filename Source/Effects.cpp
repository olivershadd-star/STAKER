#include "Effects.h"

namespace emp
{
static float expMap (float v, float lo, float hi) { return lo * std::pow (hi / lo, juce::jlimit (0.0f, 1.0f, v)); }
static float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

static const int kDelaySteps[] = { 1, 2, 3, 4, 6, 8 };
static const char* kDelayLabels[] = { "1/16", "1/8", "3/16", "1/4", "3/8", "1/2" };
juce::String tripleChainName (float v);

const juce::Array<FxType>& fxTypes()
{
    static const juce::Array<FxType> types = []
    {
        juce::Array<FxType> t;
        t.add ({ "filtre",   T ("Filtre"),             { "Cutoff", T ("Réso"), "Type", "Drive" },          { 0.7f, 0.2f, 0.0f, 0.0f } });
        t.add ({ "triple10", T ("Triple Drive (ANKS)"), { "Drive", "Tone", T ("Chaîne"), "Mix" },            { 0.35f, 0.85f, 0.2f, 1.0f } });
        t.add ({ "comp",     T ("Compresseur"),        { "Seuil", "Ratio", "Release", "Gain" },             { 0.6f, 0.3f, 0.3f, 0.2f } });
        t.add ({ "punch",    T ("Punch"),              { "Attaque", "Sustain", "Gain", "" },                { 0.7f, 0.5f, 0.5f, 0.0f } });
        t.add ({ "vco",      T ("VCO / table d'onde"), { T ("Fréquence"), "Forme", "Profondeur", "Mode" },  { 0.5f, 0.0f, 0.5f, 0.0f } });
        t.add ({ "plieur",   T ("Plieur d'onde"),      { "Pli", T ("Symétrie"), "Mix", "Volume" },          { 0.3f, 0.5f, 1.0f, 0.5f } });
        t.add ({ "crush",    T ("Bitcrush"),           { "Bits", T ("Réduction"), "Mix", "" },              { 0.5f, 0.2f, 1.0f, 0.0f } });
        t.add ({ "delay",    T ("Delay synchro"),      { "Temps", "Feedback", "Mix", "Filtre" },            { 0.6f, 0.4f, 0.3f, 0.6f } });
        return t;
    }();
    return types;
}

const FxType* findFxType (const juce::String& id)
{
    for (auto& t : fxTypes()) if (t.id == id) return &t;
    return nullptr;
}

juce::String formatFxParam (const juce::String& type, int i, float v)
{
    auto pct = [] (float x) { return juce::String (juce::roundToInt (x * 100)) + " %"; };
    if (type == "filtre")
    {
        if (i == 0) { auto hz = expMap (v, 20.0f, 20000.0f); return hz >= 1000 ? juce::String (hz / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz"; }
        if (i == 2) return v < 0.34f ? "Passe-bas" : (v < 0.67f ? "Passe-bande" : "Passe-haut");
        return pct (v);
    }
    if (type == "comp")
    {
        if (i == 0) return juce::String (-40.0f + v * 40.0f, 1) + " dB";
        if (i == 1) return juce::String (1.0f + v * 19.0f, 1) + ":1";
        if (i == 2) return juce::String (juce::roundToInt (20 + v * 480)) + " ms";
        if (i == 3) return "+" + juce::String (v * 24.0f, 1) + " dB";
    }
    if (type == "vco")
    {
        if (i == 0) { auto hz = expMap (v, 0.1f, 2000.0f); return hz < 10 ? juce::String (hz, 2) + " Hz" : juce::String (juce::roundToInt (hz)) + " Hz"; }
        if (i == 1) return v < 0.25f ? T ("Sinus") : v < 0.5f ? T ("Triangle") : v < 0.75f ? T ("Dent de scie") : T ("Carré");
        if (i == 3) return v < 0.5f ? "Ring" : "AM";
    }
    if (type == "crush")
    {
        if (i == 0) return juce::String (juce::roundToInt (16 - v * 14)) + " bits";
        if (i == 1) return "x" + juce::String (1 + juce::roundToInt (v * 39));
    }
    if (type == "delay" && i == 0)
        return kDelayLabels[juce::jlimit (0, 5, (int) (v * 5.999f))];
    if (type == "punch" && i < 2)
        return (v >= 0.5f ? "+" : "") + juce::String (juce::roundToInt ((v - 0.5f) * 200)) + " %";
    if (type == "triple10")
    {
        if (i == 0) return "+" + juce::String (v * 36.0f, 1) + " dB";
        if (i == 1) { auto hz = expMap (v, 200.0f, 20000.0f); return hz >= 1000 ? juce::String (hz / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz"; }
        if (i == 2) return tripleChainName (v);
        return pct (v);
    }
    if ((type == "plieur" || type == "punch") && (i == 3 || (type == "punch" && i == 2)))
        return juce::String ((v - 0.5f) * 24.0f, 1) + " dB";
    return pct (v);
}

// ----------------------------------------------------------------- Filtre
class FilterFx : public Effect
{
public:
    void prepare (double sr, int) override { rate = (float) sr; reset(); }
    void reset() override { for (auto& s : st) s = 0; smoothCut = -1; }
    void process (float* L, float* R, int n, const std::array<float, kFxParams>& p, double) override
    {
        if (smoothCut < 0) smoothCut = p[0];
        const float k = 2.0f - 1.96f * p[1];
        const int mode = p[2] < 0.34f ? 0 : (p[2] < 0.67f ? 1 : 2);
        const float drive = 1.0f + p[3] * 9.0f;
        for (int i = 0; i < n; ++i)
        {
            smoothCut += 0.002f * (p[0] - smoothCut);
            const float fc = juce::jmin (expMap (smoothCut, 20.0f, 20000.0f), rate * 0.45f);
            const float g = std::tan (juce::MathConstants<float>::pi * fc / rate);
            const float a1 = 1.0f / (1.0f + g * (g + k));
            float* ch[2] = { L, R };
            for (int c = 0; c < 2; ++c)
            {
                float v0 = ch[c][i];
                if (p[3] > 0.001f) v0 = std::tanh (v0 * drive) / std::tanh (drive);
                float& ic1 = st[c * 2], & ic2 = st[c * 2 + 1];
                const float v1 = a1 * (ic1 + g * (v0 - ic2));
                const float v2 = ic2 + g * v1;
                ic1 = 2 * v1 - ic1;
                ic2 = 2 * v2 - ic2;
                ch[c][i] = mode == 0 ? v2 : (mode == 1 ? v1 * k : v0 - k * v1 - v2);
            }
        }
    }
private:
    float rate = 48000, smoothCut = -1;
    float st[4] {};
};

// ----------------------------------------------------------------- Triple Drive (ANKS)
// Portage du moteur d'ANKS Triple Drive (dépôt TripleDist, licence MIT) :
// 3 étages en série (Soft = tanh, Hard = écrêtage, Fold = repliement),
// chacun avec drive, tone (passe-bas), blocage DC 10 Hz ; suréchantillonnage x4.
// Dans l'Empileur, les 4 boutons pilotent : Drive, Tone, Chaîne (quels étages), Mix.
struct TripleChain { const char* name; int types[3]; };   // type par étage : 0 Soft, 1 Hard, 2 Fold, -1 éteint
static const TripleChain kChains[] = {
    { "Soft",               { 0, -1, -1 } },
    { "Soft > Hard",        { 0,  1, -1 } },
    { "Soft > Hard > Fold", { 0,  1,  2 } },
    { "Hard",               { 1, -1, -1 } },
    { "Fold",               { 2, -1, -1 } },
    { "Soft > Fold",        { 0,  2, -1 } },
};
static constexpr int kNumChains = 6;
static int chainIndex (float v) { return juce::jlimit (0, kNumChains - 1, (int) (v * (kNumChains - 0.001f))); }
juce::String tripleChainName (float v) { return kChains[chainIndex (v)].name; }

class TripleDriveFx : public Effect
{
public:
    TripleDriveFx()
    {
        // filtre anti-repliement : sinc fenêtré (Kaiser), coupure à la moitié du Nyquist d'origine
        const int N = kTaps;
        const double fc = 0.5 / kFactor * 0.9;          // marge sous le Nyquist d'origine
        double sum = 0;
        for (int i = 0; i < N; ++i)
        {
            const double m = i - (N - 1) / 2.0;
            const double sinc = m == 0 ? 2 * fc : std::sin (2 * juce::MathConstants<double>::pi * fc * m) / (juce::MathConstants<double>::pi * m);
            const double r = 2.0 * i / (N - 1) - 1.0;
            const double w = bessel0 (8.0 * std::sqrt (juce::jmax (0.0, 1 - r * r))) / bessel0 (8.0);
            h[(size_t) i] = (float) (sinc * w);
            sum += sinc * w;
        }
        for (auto& x : h) x = (float) (x / sum);
    }

    void prepare (double sr, int) override { hi = (float) (sr * kFactor); reset(); }

    void reset() override
    {
        for (auto& c : upHist) c.fill (0);
        for (auto& c : downHist) c.fill (0);
        for (auto& c : dryHist) c.fill (0);
        for (auto& st : stages) { st.low[0] = st.low[1] = st.dcIn[0] = st.dcIn[1] = st.dcOut[0] = st.dcOut[1] = 0; }
        upPos = downPos = dryPos = 0;
        first = true;
    }

    void process (float* L, float* R, int n, const std::array<float, kFxParams>& p, double) override
    {
        // cibles des réglages (lissées sur le bloc)
        const float driveDb = p[0] * 36.0f;
        const float tTone = expMap (p[1], 200.0f, 20000.0f);
        const auto& chain = kChains[chainIndex (p[2])];
        const float tMix = p[3];
        const float tOut = juce::Decibels::decibelsToGain (-6.0f * p[0]);   // comme le plug-in : -6 dB quand on pousse
        float tDrive[3], tOn[3];
        int active = 0;
        for (int s = 0; s < 3; ++s)
        {
            tOn[s] = chain.types[s] >= 0 ? 1.0f : 0.0f;
            if (tOn[s] > 0) { stages[(size_t) s].type = chain.types[s]; ++active; }
            tDrive[s] = juce::Decibels::decibelsToGain (s == 0 ? driveDb : driveDb * 0.5f);
        }
        if (first)
        {
            for (int s = 0; s < 3; ++s) { stages[(size_t) s].drive = tDrive[s]; stages[(size_t) s].on = tOn[s]; }
            tone = tTone; mix = tMix; out = tOut;
            first = false;
        }

        const float inc = 1.0f / (float) juce::jmax (1, n);
        float dDrive[3], dOn[3];
        for (int s = 0; s < 3; ++s)
        {
            dDrive[s] = (tDrive[s] - stages[(size_t) s].drive) * inc;
            dOn[s] = (tOn[s] - stages[(size_t) s].on) * inc;
        }
        const float dTone = (tTone - tone) * inc, dMix = (tMix - mix) * inc, dOut = (tOut - out) * inc;
        const float dcCoef = std::exp (-2.0f * juce::MathConstants<float>::pi * 10.0f / hi);
        float* ch[2] = { L, R };

        for (int i = 0; i < n; ++i)
        {
            for (int s = 0; s < 3; ++s) { stages[(size_t) s].drive += dDrive[s]; stages[(size_t) s].on += dOn[s]; }
            tone += dTone; mix += dMix; out += dOut;
            const float a = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * tone / hi);

            for (int c = 0; c < 2; ++c)
            {
                float x = ch[c][i];
                if (! std::isfinite (x)) x = 0;

                // signal sec retardé de la latence du suréchantillonnage (16 échantillons)
                auto& dh = dryHist[(size_t) c];
                const float dry = dh[(size_t) dryPos];
                dh[(size_t) dryPos] = x;

                // montée x4 (polyphase), traitement, descente x4
                auto& uh = upHist[(size_t) c];
                uh[(size_t) upPos] = x;
                float wetSum = 0;
                for (int ph = 0; ph < kFactor; ++ph)
                {
                    float up = 0;
                    for (int k = ph, j = 0; k < kTaps; k += kFactor, ++j)
                        up += h[(size_t) k] * uh[(size_t) ((upPos - j + kHist) % kHist)];
                    up *= (float) kFactor;

                    float y = up;
                    for (int s = 0; s < 3; ++s)
                    {
                        auto& st = stages[(size_t) s];
                        if (st.on <= 0.0001f) continue;
                        const float z = juce::jlimit (-1.0e6f, 1.0e6f, y * st.drive);
                        float shaped;
                        if (st.type == 0)      shaped = std::tanh (z);
                        else if (st.type == 1) shaped = juce::jlimit (-1.0f, 1.0f, z);
                        else                   shaped = (2.0f / juce::MathConstants<float>::pi) * std::asin (std::sin (z * juce::MathConstants<float>::halfPi));
                        st.low[c] += a * (shaped - st.low[c]);
                        const float wet = st.low[c] - st.dcIn[c] + dcCoef * st.dcOut[c];
                        st.dcIn[c] = st.low[c];
                        st.dcOut[c] = wet;
                        y = y + st.on * (wet - y);
                    }

                    // filtre de descente (on n'en garde qu'un sur quatre)
                    auto& dhs = downHist[(size_t) c];
                    dhs[(size_t) ((downPos + ph) % kTaps)] = y;
                    if (ph == kFactor - 1)
                    {
                        const int newest = (downPos + ph) % kTaps;
                        for (int k = 0; k < kTaps; ++k)
                            wetSum += h[(size_t) k] * dhs[(size_t) ((newest - k + kTaps) % kTaps)];
                    }
                }
                const float res = dry + (wetSum - dry) * mix;
                ch[c][i] = std::isfinite (res) ? res * out : 0.0f;
            }
            upPos = (upPos + 1) % kHist;
            downPos = (downPos + kFactor) % kTaps;
            dryPos = (dryPos + 1) % kDryLen;
        }
        juce::ignoreUnused (active);
    }

private:
    static double bessel0 (double x)
    {
        double s = 1, t = 1;
        for (int k = 1; k < 30; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; }
        return s;
    }
    static constexpr int kFactor = 4, kTaps = 65, kHist = (kTaps + kFactor - 1) / kFactor + 1, kDryLen = 16;
    struct Stage { int type = 0; float drive = 1, on = 0; float low[2] {}, dcIn[2] {}, dcOut[2] {}; };
    std::array<Stage, 3> stages;
    std::array<float, kTaps> h {};
    std::array<std::array<float, kHist>, 2> upHist {};
    std::array<std::array<float, kTaps>, 2> downHist {};
    std::array<std::array<float, kDryLen>, 2> dryHist {};
    int upPos = 0, downPos = 0, dryPos = 0;
    float hi = 192000, tone = 18000, mix = 1, out = 1;
    bool first = true;
};

// ----------------------------------------------------------------- Compresseur
class CompFx : public Effect
{
public:
    void prepare (double sr, int) override { rate = (float) sr; env = 0; }
    void reset() override { env = 0; }
    void process (float* L, float* R, int n, const std::array<float, kFxParams>& p, double) override
    {
        const float thr = -40.0f + p[0] * 40.0f;
        const float ratio = 1.0f + p[1] * 19.0f;
        const float att = std::exp (-1.0f / (0.003f * rate));
        const float rel = std::exp (-1.0f / ((0.02f + p[2] * 0.48f) * rate));
        const float makeup = dbToGain (p[3] * 24.0f);
        for (int i = 0; i < n; ++i)
        {
            const float lvl = juce::jmax (std::abs (L[i]), std::abs (R[i]));
            env = lvl > env ? att * env + (1 - att) * lvl : rel * env + (1 - rel) * lvl;
            const float db = juce::Decibels::gainToDecibels (env, -100.0f);
            const float over = db - thr;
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
    void process (float* L, float* R, int n, const std::array<float, kFxParams>& p, double) override
    {
        auto coef = [this] (float ms) { return std::exp (-1.0f / (ms * 0.001f * rate)); };
        const float fa = coef (0.5f), fr = coef (30.0f), sa = coef (15.0f), sr = coef (30.0f), la = coef (5.0f), lr = coef (400.0f);
        const float atk = (p[0] - 0.5f) * 2.0f, sus = (p[1] - 0.5f) * 2.0f;
        const float out = dbToGain ((p[2] - 0.5f) * 24.0f);
        for (int i = 0; i < n; ++i)
        {
            const float x = juce::jmax (std::abs (L[i]), std::abs (R[i])) + 1e-5f;
            fast = x > fast ? fa * fast + (1 - fa) * x : fr * fast + (1 - fr) * x;
            slow = x > slow ? sa * slow + (1 - sa) * x : sr * slow + (1 - sr) * x;
            lng  = x > lng  ? la * lng  + (1 - la) * x : lr * lng  + (1 - lr) * x;
            float g = std::pow (fast / slow, atk * 2.0f) * std::pow (lng / fast, sus * 1.5f);
            g = juce::jlimit (0.0f, 8.0f, g) * out;
            L[i] *= g;
            R[i] *= g;
        }
    }
private:
    float rate = 48000, fast = 1e-4f, slow = 1e-4f, lng = 1e-4f;
};

// ----------------------------------------------------------------- VCO / table d'onde
class VcoFx : public Effect
{
public:
    void prepare (double sr, int) override { rate = (float) sr; phase = 0; }
    void reset() override { phase = 0; }
    void process (float* L, float* R, int n, const std::array<float, kFxParams>& p, double) override
    {
        const float hz = expMap (p[0], 0.1f, 2000.0f);
        const float inc = hz / rate;
        const float shape = p[1] * 3.0f;          // morph sinus -> triangle -> scie -> carré
        const int s0 = juce::jlimit (0, 2, (int) shape);
        const float frac = shape - (float) s0;
        const bool ring = p[3] < 0.5f;
        for (int i = 0; i < n; ++i)
        {
            const float o = (1 - frac) * wave (s0, phase) + frac * wave (s0 + 1, phase);
            const float m = ring ? (1 - p[2]) + p[2] * o : 1.0f - p[2] * (0.5f - 0.5f * o);
            L[i] *= m;
            R[i] *= m;
            phase += inc;
            if (phase >= 1) phase -= 1;
        }
    }
private:
    static float wave (int s, float ph)
    {
        switch (s)
        {
            case 0:  return std::sin (ph * juce::MathConstants<float>::twoPi);
            case 1:  return ph < 0.5f ? 4 * ph - 1 : 3 - 4 * ph;
            case 2:  return 2 * ph - 1;
            default: return ph < 0.5f ? 1.0f : -1.0f;
        }
    }
    float rate = 48000, phase = 0;
};

// ----------------------------------------------------------------- Plieur d'onde
class FoldFx : public Effect
{
public:
    void prepare (double, int) override {}
    void process (float* L, float* R, int n, const std::array<float, kFxParams>& p, double) override
    {
        const float gain = 1.0f + p[0] * 12.0f;
        const float bias = (p[1] - 0.5f) * 1.5f;
        const float vol = dbToGain ((p[3] - 0.5f) * 24.0f);
        float* ch[2] = { L, R };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                const float dry = ch[c][i];
                const float y = std::sin ((dry * gain + bias) * juce::MathConstants<float>::halfPi) - std::sin (bias * juce::MathConstants<float>::halfPi);
                ch[c][i] = (dry * (1 - p[2]) + y * p[2]) * vol;
            }
    }
};

// ----------------------------------------------------------------- Bitcrush
class CrushFx : public Effect
{
public:
    void prepare (double, int) override { reset(); }
    void reset() override { hold[0] = hold[1] = 0; counter = 0; }
    void process (float* L, float* R, int n, const std::array<float, kFxParams>& p, double) override
    {
        const float levels = std::pow (2.0f, 16.0f - p[0] * 14.0f) * 0.5f;
        const int down = 1 + juce::roundToInt (p[1] * 39);
        for (int i = 0; i < n; ++i)
        {
            if (counter++ % down == 0)
            {
                hold[0] = std::round (L[i] * levels) / levels;
                hold[1] = std::round (R[i] * levels) / levels;
            }
            L[i] = L[i] * (1 - p[2]) + hold[0] * p[2];
            R[i] = R[i] * (1 - p[2]) + hold[1] * p[2];
        }
    }
private:
    float hold[2] {};
    int counter = 0;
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
    void process (float* L, float* R, int n, const std::array<float, kFxParams>& p, double bpm) override
    {
        const int steps = kDelaySteps[juce::jlimit (0, 5, (int) (p[0] * 5.999f))];
        const int size = buf.getNumSamples();
        const int d = juce::jlimit (1, size - 1, (int) (steps * rate * 60.0 / juce::jmax (40.0, bpm) / 4.0));
        const float fb = p[1] * 0.92f;
        const float a = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * expMap (p[3], 300.0f, 18000.0f) / rate);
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
                ch[c][i] += delayed * p[2];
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
    if (id == "filtre")   return std::make_unique<FilterFx>();
    if (id == "triple10") return std::make_unique<TripleDriveFx>();
    if (id == "comp")     return std::make_unique<CompFx>();
    if (id == "punch")    return std::make_unique<PunchFx>();
    if (id == "vco")      return std::make_unique<VcoFx>();
    if (id == "plieur")   return std::make_unique<FoldFx>();
    if (id == "crush")    return std::make_unique<CrushFx>();
    if (id == "delay")    return std::make_unique<DelayFx>();
    return {};
}
}
