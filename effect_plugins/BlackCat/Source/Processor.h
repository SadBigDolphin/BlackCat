#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Drive.h"

namespace blackcat
{
inline constexpr const char* ids[] {"distortion","filter","volume","bypass","oversampling"};
inline constexpr const char* names[] {"Distortion","Filter","Volume","Bypass","Oversampling"};
inline constexpr float initial[] {.45f, .5f, .5f, 0, 0};

class Processor final : public juce::AudioProcessor
{
public:
    Processor();
    juce::AudioProcessorValueTreeState state;
    std::atomic<float> activity{0};
    Settings settings() const;
    void prepareToPlay(double,int) override;
    void reset() override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter(ids[3]); }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return .1; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
private:
    Drive engine;
    std::atomic<float>* params[std::size(ids)]{};
};
}
