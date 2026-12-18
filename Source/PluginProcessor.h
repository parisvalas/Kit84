#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/DrumEngine.h"
#include <atomic>

class Kit84Processor : public juce::AudioProcessor
{
public:
    Kit84Processor();

    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Kit84"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void auditionInstrument (int inst) { pendingAudition.store (inst); }

    juce::AudioProcessorValueTreeState state;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    void pullParams();

    kit84::DrumEngine engine;
    std::atomic<float>* pLevel[kit84::NumInst] {};
    std::atomic<float>* pTune[kit84::NumInst] {};
    std::atomic<float>* pDecay[kit84::NumInst] {};
    std::atomic<float>* pPan[kit84::NumInst] {};
    std::atomic<float>* pModel = nullptr, *pLofi = nullptr, *pDrive = nullptr, *pVel = nullptr, *pMaster = nullptr;
    std::atomic<int> pendingAudition { -1 };
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Kit84Processor)
};
