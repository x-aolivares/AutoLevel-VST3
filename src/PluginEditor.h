#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// Editor provisional de fase 2 (ganancia manual + medición visible).
// La interfaz final se implementa después de aprobar el boceto.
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
    void updateMeterLabels();
    static juce::String formatDb(float value);

    AutoLevelAudioProcessor& audioProcessor;

    juce::Slider gainSlider;
    juce::Label gainLabel;
    juce::Label titleLabel;

    juce::ComboBox unitSelector;
    juce::Label unitLabel;
    juce::Label inputLabel;
    juce::Label outputLabel;
    juce::Label inputValueLabel;
    juce::Label outputValueLabel;
    juce::Label inputPeakLabel;
    juce::Label outputPeakLabel;
    juce::Label noteLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> gainAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoLevelAudioProcessorEditor)
};
