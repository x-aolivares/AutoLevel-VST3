#include "PluginEditor.h"

AutoLevelAudioProcessorEditor::AutoLevelAudioProcessorEditor(AutoLevelAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    setSize(560, 340);

    titleLabel.setText("AutoLevel (fase 3: objetivo -> ganancia automatica)", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(titleLabel);

    targetLabel.setText("Objetivo (perilla)", juce::dontSendNotification);
    targetLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(targetLabel);

    targetSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    targetSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 90, 24);
    targetSlider.setColour(juce::Slider::thumbColourId, juce::Colour::fromRGB(0xd6, 0xa8, 0x5a));
    addAndMakeVisible(targetSlider);

    targetValueLabel.setJustificationType(juce::Justification::centred);
    targetValueLabel.setText("-15.0", juce::dontSendNotification);
    addAndMakeVisible(targetValueLabel);

    unitLabel.setText("Unidad", juce::dontSendNotification);
    addAndMakeVisible(unitLabel);
    unitSelector.addItem("LUFS", 1);
    unitSelector.addItem("RMS", 2);
    addAndMakeVisible(unitSelector);

    speedLabel.setText("Velocidad", juce::dontSendNotification);
    addAndMakeVisible(speedLabel);
    speedSelector.addItem("Lenta (5 s)", 1);
    speedSelector.addItem("Media (3 s)", 2);
    speedSelector.addItem("Rapida (1 s)", 3);
    addAndMakeVisible(speedSelector);

    fixButton.setButtonText("Fijar");
    addAndMakeVisible(fixButton);

    lookaheadButton.setButtonText("Lookahead 3 s");
    addAndMakeVisible(lookaheadButton);

    auto setupValue = [this](juce::Label& label)
    {
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::backgroundColourId, juce::Colour::fromRGB(0x1a, 0x1c, 0x20));
        label.setColour(juce::Label::outlineColourId, juce::Colour::fromRGB(0x55, 0x55, 0x55));
        addAndMakeVisible(label);
    };

    inputLabel.setText("Entrada", juce::dontSendNotification);
    inputLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(inputLabel);
    outputLabel.setText("Salida", juce::dontSendNotification);
    outputLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(outputLabel);

    setupValue(inputValueLabel);
    setupValue(outputValueLabel);
    setupValue(inputPeakLabel);
    setupValue(outputPeakLabel);
    setupValue(gainValueLabel);

    gainLabel.setText("Ganancia aplicada", juce::dontSendNotification);
    gainLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(gainLabel);

    noteLabel.setText("Ganancia = objetivo - nivel de entrada. Sin compresion/limitador.", juce::dontSendNotification);
    noteLabel.setJustificationType(juce::Justification::centred);
    noteLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.7f));
    addAndMakeVisible(noteLabel);

    versionLabel.setText("v" AUTOLEVEL_VERSION, juce::dontSendNotification);
    versionLabel.setJustificationType(juce::Justification::centredRight);
    versionLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.45f));
    addAndMakeVisible(versionLabel);

    auto& params = audioProcessor.getParameters();
    targetAttachment = std::make_unique<SliderAttachment>(params, AutoLevelAudioProcessor::targetParamId, targetSlider);
    unitAttachment = std::make_unique<ComboAttachment>(params, AutoLevelAudioProcessor::unitParamId, unitSelector);
    speedAttachment = std::make_unique<ComboAttachment>(params, AutoLevelAudioProcessor::speedParamId, speedSelector);
    fixAttachment = std::make_unique<ButtonAttachment>(params, AutoLevelAudioProcessor::fixParamId, fixButton);
    lookaheadAttachment = std::make_unique<ButtonAttachment>(params, AutoLevelAudioProcessor::lookaheadParamId, lookaheadButton);

    startTimerHz(15);
    updateDisplays();
}

void AutoLevelAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour::fromRGB(0x2a, 0x2d, 0x31));
}

void AutoLevelAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(16);
    titleLabel.setBounds(area.removeFromTop(26));
    area.removeFromTop(10);

    auto main = area.removeFromTop(170);
    auto left = main.removeFromLeft(180).reduced(8);
    auto right = main.reduced(8);

    targetLabel.setBounds(left.removeFromTop(20));
    targetSlider.setBounds(left.removeFromTop(120).reduced(10));
    targetValueLabel.setBounds(left.removeFromTop(20));

    auto labelsRow = right.removeFromTop(20);
    inputLabel.setBounds(labelsRow.removeFromLeft(labelsRow.getWidth() / 2));
    outputLabel.setBounds(labelsRow);

    auto valuesRow = right.removeFromTop(36);
    inputValueLabel.setBounds(valuesRow.removeFromLeft(valuesRow.getWidth() / 2).reduced(4));
    outputValueLabel.setBounds(valuesRow.reduced(4));

    auto peaksRow = right.removeFromTop(36);
    inputPeakLabel.setBounds(peaksRow.removeFromLeft(peaksRow.getWidth() / 2).reduced(4));
    outputPeakLabel.setBounds(peaksRow.reduced(4));

    right.removeFromTop(8);
    gainLabel.setBounds(right.removeFromTop(20));
    gainValueLabel.setBounds(right.removeFromTop(34).reduced(4));

    auto controls = area.removeFromTop(34);
    unitLabel.setBounds(controls.removeFromLeft(50));
    unitSelector.setBounds(controls.removeFromLeft(90));
    controls.removeFromLeft(12);
    speedLabel.setBounds(controls.removeFromLeft(65));
    speedSelector.setBounds(controls.removeFromLeft(140));
    controls.removeFromLeft(12);
    fixButton.setBounds(controls.removeFromLeft(90));
    controls.removeFromLeft(12);
    lookaheadButton.setBounds(controls.removeFromLeft(130));

    area.removeFromTop(8);
    auto footer = area.removeFromTop(24);
    versionLabel.setBounds(footer.removeFromRight(80));
    noteLabel.setBounds(footer);
}

void AutoLevelAudioProcessorEditor::timerCallback()
{
    updateDisplays();
}

juce::String AutoLevelAudioProcessorEditor::formatLevel(float value, bool isLufs)
{
    if (value <= -99.0f)
        return "-inf";
    return juce::String(value, 1, false) + (isLufs ? " LUFS" : " dBFS");
}

void AutoLevelAudioProcessorEditor::updateDisplays()
{
    const bool isLufs = (unitSelector.getSelectedId() == 1);
    const float target = (float) targetSlider.getValue();
    const float inLevel = isLufs ? audioProcessor.getInputLufs() : audioProcessor.getInputRms();
    const float outLevel = isLufs ? audioProcessor.getOutputLufs() : audioProcessor.getOutputRms();
    const float inPeak = audioProcessor.getInputPeakDbfs();
    const float outPeak = audioProcessor.getOutputPeakDbfs();
    const float gainDb = audioProcessor.getAppliedGainDb();

    targetValueLabel.setText(juce::String(target, 1, false) + (isLufs ? " LUFS" : " dBFS"), juce::dontSendNotification);
    inputValueLabel.setText(formatLevel(inLevel, isLufs), juce::dontSendNotification);
    outputValueLabel.setText(formatLevel(outLevel, isLufs), juce::dontSendNotification);
    inputPeakLabel.setText("Pico: " + (inPeak <= -99.0f ? juce::String("-inf") : juce::String(inPeak, 1, false) + " dBFS"),
                           juce::dontSendNotification);
    outputPeakLabel.setText("Pico: " + (outPeak <= -99.0f ? juce::String("-inf") : juce::String(outPeak, 1, false) + " dBFS"),
                            juce::dontSendNotification);

    const bool inClip = inPeak > 0.0f;
    const bool outClip = outPeak > 0.0f;
    inputPeakLabel.setColour(juce::Label::textColourId, inClip ? juce::Colours::red : juce::Colours::white);
    outputPeakLabel.setColour(juce::Label::textColourId, outClip ? juce::Colours::red : juce::Colours::white);

    const juce::String fixText = audioProcessor.isFixEnabled() ? " [FIJADO]" : "";
    gainValueLabel.setText((gainDb >= 0.0f ? "+" : "") + juce::String(gainDb, 2, false) + " dB" + fixText,
                           juce::dontSendNotification);
}
