#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class AutoLevelLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AutoLevelLookAndFeel();

    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;

    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox&) override;

    void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;
};

class AutoLevelAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit AutoLevelAudioProcessorEditor(AutoLevelAudioProcessor&);
    ~AutoLevelAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateDisplays();
    void drawMetalBackground(juce::Graphics&, juce::Rectangle<float>);
    void drawMeter(juce::Graphics&, juce::Rectangle<float>, float levelDb, const juce::String& label, const juce::String& valueText);
    void drawGainBar(juce::Graphics&, juce::Rectangle<float>);
    void drawTopBar(juce::Graphics&, juce::Rectangle<float>);

    static juce::String formatLevel(float value, bool isLufs);
    static float levelToMeterPos(float db);

    AutoLevelAudioProcessor& audioProcessor;
    AutoLevelLookAndFeel lookAndFeel;

    juce::Slider targetSlider;
    juce::Label targetValueLabel;
    juce::Label targetUnitLabel;

    juce::ComboBox unitSelector;
    juce::ComboBox speedSelector;
    juce::ToggleButton fixButton;
    juce::ToggleButton lookaheadButton;

    juce::TextButton presetButton { "Preset" };
    juce::TextButton abButton { "A/B" };
    juce::TextButton undoButton { "Deshacer" };
    juce::ToggleButton bypassButton { "BYPASS" };

    juce::Label versionLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> targetAttachment;
    std::unique_ptr<ComboAttachment> unitAttachment;
    std::unique_ptr<ComboAttachment> speedAttachment;
    std::unique_ptr<ButtonAttachment> fixAttachment;
    std::unique_ptr<ButtonAttachment> lookaheadAttachment;
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    // A/B snapshot simple (UI only)
    juce::ValueTree snapshotA;
    juce::ValueTree snapshotB;
    bool isB = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoLevelAudioProcessorEditor)
};
