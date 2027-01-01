#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class AutoLevelAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit AutoLevelAudioProcessorEditor(AutoLevelAudioProcessor&);
    ~AutoLevelAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateDisplays();
    static juce::String formatLevel(float value, bool isLufs);

    AutoLevelAudioProcessor& audioProcessor;

    juce::Label titleLabel;

    juce::Slider targetSlider;
    juce::Label targetLabel;
    juce::Label targetValueLabel;

    juce::ComboBox unitSelector;
    juce::Label unitLabel;
    juce::ComboBox speedSelector;
    juce::Label speedLabel;
    juce::ToggleButton fixButton;
    juce::ToggleButton lookaheadButton;

    juce::Label inputLabel;
    juce::Label outputLabel;
    juce::Label inputValueLabel;
    juce::Label outputValueLabel;
    juce::Label inputPeakLabel;
    juce::Label outputPeakLabel;
    juce::Label gainLabel;
    juce::Label gainValueLabel;
    juce::Label noteLabel;
    juce::Label versionLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> targetAttachment;
    std::unique_ptr<ComboAttachment> unitAttachment;
    std::unique_ptr<ComboAttachment> speedAttachment;
    std::unique_ptr<ButtonAttachment> fixAttachment;
    std::unique_ptr<ButtonAttachment> lookaheadAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoLevelAudioProcessorEditor)
};
