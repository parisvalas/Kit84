#include "PluginProcessor.h"
#include "PanelEditor.h"

using namespace kit84;

static juce::String pid (int i, const char* what) { return juce::String (instId (i)) + "_" + what; }

juce::AudioProcessorValueTreeState::ParameterLayout Kit84Processor::makeLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "model", 1 }, "Machine", StringArray { "909", "DrumTraks" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "lofi", 1 }, "Lo-Fi", NormalisableRange<float> (0, 1), 0.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "Drive", NormalisableRange<float> (0, 1), 0.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "velsens", 1 }, "Velocity", NormalisableRange<float> (0, 1), 0.7f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "master", 1 }, "Master", NormalisableRange<float> (0, 1), 0.8f));
    for (int i = 0; i < NumInst; ++i)
    {
        const String n (instName (i));
        const float defLevel = (i == Crash || i == Ride) ? 0.65f : 0.8f;
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "level"), 1 }, n + " Level", NormalisableRange<float> (0, 1), defLevel));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "tune"), 1 }, n + " Tune", NormalisableRange<float> (-12, 12, 0.01f), 0.0f,
                                                      AudioParameterFloatAttributes().withLabel ("st")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "decay"), 1 }, n + " Decay", NormalisableRange<float> (0, 1), 0.5f));
        const float defPan = i == ClosedHat || i == OpenHat ? 0.25f : i == LowTom ? -0.35f : i == HiTom ? 0.35f
                           : i == Ride ? 0.3f : i == Crash ? -0.25f : i == Tambourine ? 0.4f : i == Cabasa ? -0.4f : 0.0f;
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "pan"), 1 }, n + " Pan", NormalisableRange<float> (-1, 1), defPan));
    }
    return l;
}

Kit84Processor::Kit84Processor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "KIT84", makeLayout())
{
    for (int i = 0; i < NumInst; ++i)
    {
        pLevel[i] = state.getRawParameterValue (pid (i, "level"));
        pTune[i]  = state.getRawParameterValue (pid (i, "tune"));
        pDecay[i] = state.getRawParameterValue (pid (i, "decay"));
        pPan[i]   = state.getRawParameterValue (pid (i, "pan"));
    }
    pModel = state.getRawParameterValue ("model");
    pLofi = state.getRawParameterValue ("lofi");
    pDrive = state.getRawParameterValue ("drive");
    pVel = state.getRawParameterValue ("velsens");
    pMaster = state.getRawParameterValue ("master");
}

void Kit84Processor::prepareToPlay (double sampleRate, int) { engine.prepare (sampleRate); }

void Kit84Processor::pullParams()
{
    for (int i = 0; i < NumInst; ++i)
        engine.inst[(size_t) i] = { pLevel[i]->load(), pTune[i]->load(), pDecay[i]->load(), pPan[i]->load() };
    engine.global.model = (int) pModel->load();
    engine.global.lofi = pLofi->load();
    engine.global.drive = pDrive->load();
    engine.global.velSens = pVel->load();
    engine.global.master = pMaster->load();
}

void Kit84Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buffer.clear();
    pullParams();
    const int aud = pendingAudition.exchange (-1);
    if (aud >= 0) engine.noteOn (instDefaultNote (aud), 0.9f);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    int pos = 0;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        const int at = juce::jlimit (0, buffer.getNumSamples(), m.samplePosition);
        if (at > pos) { engine.render (L + pos, R + pos, at - pos); pos = at; }
        if (msg.isNoteOn()) engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
    }
    if (pos < buffer.getNumSamples()) engine.render (L + pos, R + pos, buffer.getNumSamples() - pos);
}

// ---------------- presets ----------------
namespace
{
struct Preset { const char* name; std::vector<std::pair<juce::String, float>> values; };
const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p {
        { "909 Kit",            { { "model", 0 } } },
        { "DrumTraks Kit",      { { "model", 1 } } },
        { "909 Hard",           { { "model", 0 }, { "drive", 0.45f }, { "kick_decay", 0.62f }, { "kick_tune", -2 }, { "snare_decay", 0.6f } } },
        { "909 Short & Tight",  { { "model", 0 }, { "kick_decay", 0.3f }, { "snare_decay", 0.3f }, { "ohh_decay", 0.3f }, { "clap_decay", 0.3f } } },
        { "DrumTraks Crunch",   { { "model", 1 }, { "lofi", 0.55f }, { "drive", 0.25f } } },
        { "DrumTraks Big Toms", { { "model", 1 }, { "ltom_decay", 0.8f }, { "mtom_decay", 0.8f }, { "htom_decay", 0.8f }, { "ltom_tune", -3 }, { "mtom_tune", -2 }, { "htom_tune", -1 } } },
    };
    return p;
}
}

int Kit84Processor::getNumPrograms() { return (int) presets().size(); }
const juce::String Kit84Processor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? presets()[(size_t) i].name : ""; }

void Kit84Processor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    currentProgram = i;
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : presets()[(size_t) i].values)
        if (auto* r = state.getParameter (id)) r->setValueNotifyingHost (r->convertTo0to1 (v));
}

void Kit84Processor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary (*xml, dest);
}
void Kit84Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType())) state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* Kit84Processor::createEditor()
{
    std::vector<ui::Group> g;
    g.push_back ({ "Machine", { "model", "lofi", "drive", "velsens", "master" }, false });
    for (int i = 0; i < NumInst; ++i)
        g.push_back ({ instName (i), { pid (i, "level"), pid (i, "tune"), pid (i, "decay"), pid (i, "pan") }, true });
    auto* e = new ui::PanelEditor (*this, state, "KIT84", "909 + DrumTraks style drum machine  -  click an instrument name to audition",
                                   juce::Colour (0xffff7a2e), std::move (g), 1100);
    e->onHeaderClick = [this] (int groupIdx) { auditionInstrument (groupIdx - 1); };
    return e;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Kit84Processor(); }
