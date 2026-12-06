// Hébergement des effets de la suite ANKS FX dans Stacker.
// Chaque effet est le vrai module de la suite (même son, mêmes réglages) :
// Stacker le prépare, lui donne son tempo et sa position, et règle ses paramètres.
#include "Effects.h"
#include "AnksFxList.h"

namespace emp
{
namespace
{
juce::String paramId (juce::AudioProcessorParameter* p)
{
    if (auto* h = dynamic_cast<juce::HostedAudioProcessorParameter*> (p)) return h->getParameterID();
    return juce::String (p->getParameterIndex());
}

bool isHidden (const juce::String& id) { return id == "bypass"; }   // l'interrupteur de l'emplacement fait office de bypass

const AnksFxEntry* findEntry (const juce::String& typeId)
{
    const auto name = typeId.fromFirstOccurrenceOf ("anks:", false, false);
    for (auto* e = kAnksFx; e->name != nullptr; ++e)
        if (name == e->name) return e;
    return nullptr;
}

// Instances gardées pour afficher les valeurs (fil de l'interface uniquement)
std::vector<std::unique_ptr<juce::AudioProcessor>>& textInstances()
{
    static std::vector<std::unique_ptr<juce::AudioProcessor>> v;
    return v;
}

// Tête de lecture fournie aux effets : tempo et position du stack
struct StackPlayHead : public juce::AudioPlayHead
{
    FxTransport t;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm (t.bpm);
        p.setPpqPosition (t.ppq);
        p.setIsPlaying (t.playing);
        p.setTimeSignature (TimeSignature { 4, 4 });
        return p;
    }
};

class AnksHostFx : public Effect
{
public:
    explicit AnksHostFx (std::unique_ptr<juce::AudioProcessor> p) : proc (std::move (p))
    {
        for (auto* prm : proc->getParameters())
            if (! isHidden (paramId (prm))) params.push_back (prm);
        last.assign (params.size(), -1.0f);
        proc->setPlayHead (&head);
    }

    void prepare (double sampleRate, int maxBlock) override
    {
        proc->setPlayConfigDetails (2, 2, sampleRate, maxBlock);
        proc->prepareToPlay (sampleRate, maxBlock);
        std::fill (last.begin(), last.end(), -1.0f);
    }

    void reset() override { proc->reset(); }

    void process (float* L, float* R, int n, const std::vector<float>& p, const FxTransport& t) override
    {
        for (size_t i = 0; i < params.size() && i < p.size(); ++i)
            if (p[i] != last[i])
            {
                params[i]->setValueNotifyingHost (p[i]);
                last[i] = p[i];
            }
        head.t = t;
        float* ch[2] = { L, R };
        juce::AudioBuffer<float> b (ch, 2, n);
        midi.clear();
        proc->processBlock (b, midi);
    }

private:
    std::unique_ptr<juce::AudioProcessor> proc;
    std::vector<juce::AudioProcessorParameter*> params;
    std::vector<float> last;
    StackPlayHead head;
    juce::MidiBuffer midi;
};
}

void addAnksTypes (std::vector<FxType>& out)
{
    std::vector<FxType> list;
    for (auto* e = kAnksFx; e->name != nullptr; ++e)
    {
        std::unique_ptr<juce::AudioProcessor> proc (e->create());
        if (proc == nullptr) continue;
        FxType t;
        t.id = juce::String ("anks:") + e->name;
        t.label = proc->getName();
        t.group = "ANKS FX";
        for (auto* prm : proc->getParameters())
        {
            const auto id = paramId (prm);
            if (isHidden (id)) continue;
            FxParam fp;
            fp.id = id;
            fp.name = prm->getName (40);
            fp.def = prm->getDefaultValue();
            const auto strings = prm->getAllValueStrings();
            if (prm->isBoolean()) fp.kind = FxParam::Toggle;
            else if (prm->isDiscrete() && ! strings.isEmpty()) { fp.kind = FxParam::Choice; fp.choices = strings; }
            const auto label = prm->getLabel();
            fp.text = [prm, label] (float v)
            {
                auto s = prm->getText (v, 24);
                return label.isNotEmpty() && ! s.endsWith (label) ? s + " " + label : s;
            };
            t.params.push_back (fp);
        }
        textInstances().push_back (std::move (proc));
        list.push_back (std::move (t));
    }
    std::sort (list.begin(), list.end(), [] (const FxType& a, const FxType& b) { return a.label < b.label; });
    for (auto& t : list) out.push_back (std::move (t));
}

std::unique_ptr<Effect> createAnksEffect (const juce::String& id)
{
    auto* e = findEntry (id);
    if (e == nullptr) return {};
    std::unique_ptr<juce::AudioProcessor> proc (e->create());
    if (proc == nullptr) return {};
    return std::make_unique<AnksHostFx> (std::move (proc));
}
}
