#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/GainProcessor.h"
#include "dsp/GainComputer.h"
#include "dsp/LevelMeter.h"

class AutoLevelAudioProcessor : public juce::AudioProcessor
{
public:
    AutoLevelAudioProcessor();
    ~AutoLevelAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getParameters() { return parameters; }

    float getInputLufs() const { return inputMeter.getLufsShortTerm(); }
    float getInputRms() const { return inputMeter.getRms(); }
    float getOutputLufs() const { return outputMeter.getLufsShortTerm(); }
    float getOutputRms() const { return outputMeter.getRms(); }
    float getInputPeakDbfs() const { return inputMeter.getPeakDbfs(); }
    float getOutputPeakDbfs() const { return outputMeter.getPeakDbfs(); }
    float getAppliedGainDb() const { return gainProcessor.getCurrentDb(); }
    bool isFixEnabled() const;

    static constexpr const char* targetParamId = "targetDb";
    static constexpr const char* speedParamId = "speed";
    static constexpr const char* fixParamId = "fix";
    static constexpr const char* unitParamId = "unit";

private:
    float getSelectedSpeedSeconds() const;
    bool isUsingLufs() const;

    juce::AudioProcessorValueTreeState parameters;
    GainProcessor gainProcessor;
    GainComputer gainComputer;
    LevelMeter inputMeter;
    LevelMeter outputMeter;

    std::atomic<float>* targetParameter = nullptr;
    std::atomic<float>* speedParameter = nullptr;
    std::atomic<float>* fixParameter = nullptr;
    std::atomic<float>* unitParameter = nullptr;
    std::atomic<float> savedGainDb { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoLevelAudioProcessor)
};
