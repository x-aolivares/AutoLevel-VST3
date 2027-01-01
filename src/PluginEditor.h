#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// Editor provisional de fase 1 (solo ganancia manual).
// La interfaz final se implementa después de aprobar el boceto.
class AutoLevelAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit AutoLevelAudioProcessorEditor(AutoLevelAudioProcessor&);
    ~AutoLevelAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    AutoLevelAudioProcessor& audioProcessor;

    juce::Slider gainSlider;
    juce::Label gainLabel;
    juce::Label titleLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> gainAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoLevelAudioProcessorEditor)
};
