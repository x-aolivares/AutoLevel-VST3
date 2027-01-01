#include "PluginEditor.h"

AutoLevelAudioProcessorEditor::AutoLevelAudioProcessorEditor(AutoLevelAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    setSize(520, 300);

    titleLabel.setText("AutoLevel (fase 2: medición, sin ajuste automático)", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(titleLabel);

    gainLabel.setText("Ganancia manual (dB)", juce::dontSendNotification);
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

    unitLabel.setText("Unidad", juce::dontSendNotification);
    unitLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(unitLabel);

    unitSelector.addItem("LUFS (short-term 3 s)", 1);
    unitSelector.addItem("RMS (3 s)", 2);
    unitSelector.setSelectedId(1);
    addAndMakeVisible(unitSelector);

    auto setupValueLabel = [this](juce::Label& label)
    {
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::backgroundColourId, juce::Colour::fromRGB(0x1a, 0x1c, 0x20));
        label.setColour(juce::Label::outlineColourId, juce::Colour::fromRGB(0x55, 0x55, 0x55));
        label.setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(label);
    };

    inputLabel.setText("Entrada", juce::dontSendNotification);
    inputLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(inputLabel);

    outputLabel.setText("Salida", juce::dontSendNotification);
    outputLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(outputLabel);

    setupValueLabel(inputValueLabel);
    setupValueLabel(outputValueLabel);
    setupValueLabel(inputPeakLabel);
    setupValueLabel(outputPeakLabel);

    noteLabel.setText("Medición sobre copia de la señal. Sin ajuste automático de ganancia.", juce::dontSendNotification);
    noteLabel.setJustificationType(juce::Justification::centred);
    noteLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.7f));
    addAndMakeVisible(noteLabel);

    startTimerHz(10);
    updateMeterLabels();
}

void AutoLevelAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour::fromRGB(0x2a, 0x2d, 0x31));
    g.setColour(juce::Colours::white.withAlpha(0.85f));
}

void AutoLevelAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(16);

    titleLabel.setBounds(area.removeFromTop(26));
    area.removeFromTop(8);

    auto topRow = area.removeFromTop(28);
    unitLabel.setBounds(topRow.removeFromLeft(60));
    topRow.removeFromLeft(8);
    unitSelector.setBounds(topRow.removeFromLeft(200));

    area.removeFromTop(12);

    auto metersArea = area.removeFromTop(110);
    auto left = metersArea.removeFromLeft(metersArea.getWidth() / 2).reduced(8);
    auto right = metersArea.reduced(8);

    gainLabel.setBounds(left.removeFromTop(20));
    gainSlider.setBounds(left.withSizeKeepingCentre(120, 90));

    auto rightTop = right.removeFromTop(20);
    inputLabel.setBounds(rightTop.removeFromLeft(rightTop.getWidth() / 2));
    outputLabel.setBounds(rightTop);

    auto valueRow = right.removeFromTop(34);
    inputValueLabel.setBounds(valueRow.removeFromLeft(valueRow.getWidth() / 2).reduced(4));
    outputValueLabel.setBounds(valueRow.reduced(4));

    auto peakRow = right.removeFromTop(34);
    inputPeakLabel.setBounds(peakRow.removeFromLeft(peakRow.getWidth() / 2).reduced(4));
    outputPeakLabel.setBounds(peakRow.reduced(4));

    area.removeFromTop(8);
    noteLabel.setBounds(area.removeFromTop(24));
}

void AutoLevelAudioProcessorEditor::timerCallback()
{
    updateMeterLabels();
}

juce::String AutoLevelAudioProcessorEditor::formatDb(float value)
{
    if (value <= -99.0f)
        return "-inf dB";
    return juce::String(value, 1, false) + " dB";
}

void AutoLevelAudioProcessorEditor::updateMeterLabels()
{
    const bool showLufs = (unitSelector.getSelectedId() == 1);
    const juce::String unit = showLufs ? " LUFS" : " dBFS (RMS)";

    const float inputValue = showLufs ? audioProcessor.getInputLufs() : audioProcessor.getInputRms();
    const float outputValue = showLufs ? audioProcessor.getOutputLufs() : audioProcessor.getOutputRms();
    const float inputPeak = audioProcessor.getInputPeakDbfs();
    const float outputPeak = audioProcessor.getOutputPeakDbfs();

    auto format = [showLufs](float value)
    {
        if (value <= -99.0f)
            return juce::String("-inf");
        if (showLufs)
            return juce::String(value, 1, false) + " LUFS";
        return juce::String(value, 1, false) + " dBFS";
    };

    inputValueLabel.setText(format(inputValue), juce::dontSendNotification);
    outputValueLabel.setText(format(outputValue), juce::dontSendNotification);

    inputPeakLabel.setText("Pico: " + formatDb(inputPeak) + "FS", juce::dontSendNotification);
    outputPeakLabel.setText("Pico: " + formatDb(outputPeak) + "FS", juce::dontSendNotification);

    const bool inputClip = inputPeak > 0.0f;
    const bool outputClip = outputPeak > 0.0f;
    inputPeakLabel.setColour(juce::Label::textColourId, inputClip ? juce::Colours::red : juce::Colours::white);
    outputPeakLabel.setColour(juce::Label::textColourId, outputClip ? juce::Colours::red : juce::Colours::white);
}
