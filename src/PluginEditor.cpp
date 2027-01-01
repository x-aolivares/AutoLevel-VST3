#include "PluginEditor.h"

AutoLevelAudioProcessorEditor::AutoLevelAudioProcessorEditor(AutoLevelAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    setSize(360, 180);

    titleLabel.setText("AutoLevel (fase 1: ganancia manual)", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(titleLabel);

    gainLabel.setText("Ganancia (dB)", juce::dontSendNotification);
    gainLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(gainLabel);

    gainSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 90, 24);
    gainSlider.setColour(juce::Slider::thumbColourId, juce::Colour::fromRGB(0x90, 0x90, 0x90));
    addAndMakeVisible(gainSlider);

    gainAttachment = std::make_unique<SliderAttachment>(
        audioProcessor.getParameters(),
        AutoLevelAudioProcessor::gainParamId,
        gainSlider);
}

void AutoLevelAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour::fromRGB(0x2a, 0x2d, 0x31));
    g.setColour(juce::Colours::white.withAlpha(0.85f));
    g.setFont(juce::FontOptions(16.0f));
}

void AutoLevelAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(16);
    titleLabel.setBounds(area.removeFromTop(28));
    area.removeFromTop(8);
    gainLabel.setBounds(area.removeFromTop(20));
    gainSlider.setBounds(area.withSizeKeepingCentre(140, 110));
}
