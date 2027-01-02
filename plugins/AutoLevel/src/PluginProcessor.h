#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/AutoGainConstants.h"
#include "dsp/AutoGainController.h"
#include "dsp/GainProcessor.h"
#include "dsp/LevelMeter.h"

namespace shapes::autolevel
{

class AudioProcessor : public juce::AudioProcessor
{
public:
    AudioProcessor();
    ~AudioProcessor() override = default;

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
    bool isBypassed() const;

    static constexpr const char* targetParamId = "targetDb";
    static constexpr const char* speedParamId = "speed";
    static constexpr const char* fixParamId = "fix";
    static constexpr const char* unitParamId = "unit";
    static constexpr const char* lookaheadParamId = "lookahead";
    static constexpr const char* bypassParamId = "bypass";

private:
    float getSelectedSpeedSeconds() const;
    bool isUsingLufs() const;
    bool isLookaheadEnabled() const;
    void updateLookaheadLatency();

    juce::AudioProcessorValueTreeState parameters;
    GainProcessor gainProcessor;
    AutoGainController autoGainController;
    LevelMeter inputMeter;
    LevelMeter outputMeter;

    // Lookahead: retrasa solo el audio, no la medición.
    std::vector<std::vector<float>> delayBuffers;
    int delayWritePosition = 0;
    int delayLengthSamples = 0;

    std::atomic<float>* targetParameter = nullptr;
    std::atomic<float>* speedParameter = nullptr;
    std::atomic<float>* fixParameter = nullptr;
    std::atomic<float>* unitParameter = nullptr;
    std::atomic<float>* lookaheadParameter = nullptr;
    std::atomic<float>* bypassParameter = nullptr;
    std::atomic<float> savedGainDb { 0.0f };

    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioProcessor)
};

} // namespace shapes::autolevel
