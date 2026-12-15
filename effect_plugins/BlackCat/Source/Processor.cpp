#include "Processor.h"

namespace blackcat
{
using namespace juce;
static AudioProcessorValueTreeState::ParameterLayout layout()
{
    AudioProcessorValueTreeState::ParameterLayout result;
    const auto percent = AudioParameterFloatAttributes()
        .withLabel("%")
        .withStringFromValueFunction([](float v, int) { return String(v * 100, 1); })
        .withValueFromStringFunction([](const String& s) { return .01f * s.getFloatValue(); });
    for (int i = 0; i < 3; ++i)
        result.add(std::make_unique<AudioParameterFloat>(ParameterID{ids[i],1},names[i],
                   NormalisableRange<float>(0,1,.001f),initial[i],percent));
    result.add(std::make_unique<AudioParameterBool>(ParameterID{ids[3],1},names[3],false));
    result.add(std::make_unique<AudioParameterChoice>(ParameterID{ids[4],1},names[4],
               StringArray{"4x","8x"},0));
    return result;
}
Processor::Processor() : AudioProcessor(BusesProperties()
    .withInput("Input", AudioChannelSet::stereo(), true)
    .withOutput("Output", AudioChannelSet::stereo(), true)), state(*this,nullptr,"BlackCat",layout())
{
    for (size_t i = 0; i < std::size(ids); ++i)
        params[i] = state.getRawParameterValue(ids[i]);
}
Settings Processor::settings() const
{
    return {params[0]->load(), params[1]->load(), params[2]->load(),
            params[3]->load() > .5f, params[4]->load() > .5f};
}
bool Processor::isBusesLayoutSupported(const BusesLayout& b) const
{
    auto s = b.getMainOutputChannelSet();
    return s == b.getMainInputChannelSet() && (s == AudioChannelSet::mono() || s == AudioChannelSet::stereo());
}
void Processor::prepareToPlay(double sr, int n)
{
    setLatencySamples(engine.prepare((float) sr, n, settings()));
    activity.store(0);
}
void Processor::reset()
{
    engine.reset(settings());
    activity.store(0);
}
void Processor::processBlock(AudioBuffer<float>& audio, MidiBuffer&)
{
    ScopedNoDenormals guard;
    if (!audio.getNumSamples()) return;
    const float peak = audio.getMagnitude(0,audio.getNumSamples());
    activity.store(jmax(peak,activity.load()));
    engine.process(audio,settings());
}
void Processor::processBlockBypassed(AudioBuffer<float>& audio, MidiBuffer&)
{
    ScopedNoDenormals guard;
    auto s = settings();
    s.bypass = true;
    engine.process(audio,s);
}
void Processor::getStateInformation(MemoryBlock& data)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml,data);
}
void Processor::setStateInformation(const void* data,int size)
{
    if (auto xml = getXmlFromBinary(data,size); xml && xml->hasTagName(state.state.getType()))
        state.replaceState(ValueTree::fromXml(*xml));
}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new blackcat::Processor; }
