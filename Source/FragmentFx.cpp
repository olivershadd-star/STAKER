// Fragment (dépôt FRAGMENT-ENGINE) dans Stacker : capte un fragment sur la grille
// et le répète, avec motifs de hauteur. Le moteur est celui du plug-in, inchangé.
#include "Effects.h"
#include FRAGMENT_ENGINE_HEADER     // Engine.h du dépôt FRAGMENT-ENGINE

namespace emp
{
namespace
{
const juce::StringArray kDivisions { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" };   // = anks::divisions
enum P { Stutter, Refresh, Repeat, PitchMode, PitchStep, Pitch1, Pitch2, Pitch3, Pitch4, Mix, In, Out, NumP };

int steps (float v, int n) { return juce::roundToInt (juce::jlimit (0.0f, 1.0f, v) * (float) n); }
juce::String semis (float v, int range)
{
    const int s = steps (v, range * 2) - range;
    return (s > 0 ? "+" : "") + juce::String (s) + " st";
}
juce::String db (float v) { const float d = -24.0f + v * 36.0f; return (d > 0 ? "+" : "") + juce::String (d, 1) + " dB"; }

class FragmentFx : public Effect
{
public:
    void prepare (double sr, int) override { rate = sr; engine.prepare (sr); }
    void reset() override { engine.reset(); }

    void process (float* L, float* R, int n, const std::vector<float>& p, const FxTransport& t) override
    {
        auto v = [&p] (int i, float def) { return i < (int) p.size() ? p[(size_t) i] : def; };
        anks::Pitch pitch;
        pitch.mode = (anks::PitchSequence) steps (v (PitchMode, 0.0f), 2);
        pitch.step = steps (v (PitchStep, 0.5f), 24) - 12;
        for (int k = 0; k < 4; ++k) pitch.pattern[(size_t) k] = steps (v (Pitch1 + k, 0.5f), 48) - 24;
        const double stutter = anks::divisions[(size_t) steps (v (Stutter, 4.0f / 6), 6)];
        const double refresh = anks::divisions[(size_t) steps (v (Refresh, 2.0f / 6), 6)];
        const double gin = std::pow (10.0, (-24.0 + v (In, 2.0f / 3) * 36.0) / 20.0);
        const double gout = std::pow (10.0, (-24.0 + v (Out, 2.0f / 3) * 36.0) / 20.0);
        const double beatPerSample = t.bpm / 60.0 / juce::jmax (1.0, rate);
        const bool repeat = v (Repeat, 1.0f) > 0.5f;
        for (int i = 0; i < n; ++i)
        {
            const auto o = engine.process ({ L[i], R[i] }, t.ppq + i * beatPerSample, t.bpm, t.playing,
                                           stutter, refresh, gin, gout, v (Mix, 1.0f), true, false, repeat, pitch);
            L[i] = o[0];
            R[i] = o[1];
        }
    }

    double rate = 48000;
    anks::Engine engine;
};
}

FxType fragmentType()
{
    FxType t;
    t.id = "fragment";
    t.label = "ANKS Fragment";
    t.group = "ANKS FX";
    auto choice = [] (const juce::String& id, const juce::String& name, const juce::StringArray& c, int def)
    {
        FxParam p; p.id = id; p.name = name; p.kind = FxParam::Choice; p.choices = c;
        p.def = (float) def / (float) juce::jmax (1, c.size() - 1);
        return p;
    };
    auto knob = [] (const juce::String& id, const juce::String& name, float def, std::function<juce::String (float)> f)
    {
        FxParam p; p.id = id; p.name = name; p.def = def; p.text = std::move (f); return p;
    };
    t.params.push_back (choice ("stutter", "Stutter", kDivisions, 4));
    t.params.push_back (choice ("refresh", "Refresh", kDivisions, 2));
    { FxParam p; p.id = "repeat"; p.name = "Repeat"; p.kind = FxParam::Toggle; p.def = 1.0f; t.params.push_back (p); }
    t.params.push_back (choice ("pitchmode", "Pitch Mode", { "Off", "Step", "Pattern" }, 0));
    t.params.push_back (knob ("pitchstep", "Pitch Step", 0.5f, [] (float v) { return semis (v, 12); }));
    for (int k = 1; k <= 4; ++k)
        t.params.push_back (knob ("pitch" + juce::String (k), "Pitch " + juce::String (k), 0.5f, [] (float v) { return semis (v, 24); }));
    t.params.push_back (knob ("mix", "Dry/Wet", 1.0f, [] (float v) { return juce::String (juce::roundToInt (v * 100)) + " %"; }));
    t.params.push_back (knob ("in", "Input", 2.0f / 3.0f, db));
    t.params.push_back (knob ("out", "Output", 2.0f / 3.0f, db));
    return t;
}

std::unique_ptr<Effect> createFragmentEffect()
{
    auto f = std::make_unique<FragmentFx>();
    return f;
}
}
