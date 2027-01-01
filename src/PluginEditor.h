#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace Ui
{
inline constexpr int kPadding = 16;
inline constexpr int kGap = 10;
inline constexpr int kTopBarHeight = 44;
inline constexpr int kControlsRowHeight = 72;
inline constexpr int kGainBarHeight = 96;
inline constexpr int kMinControlHeight = 28;
inline constexpr int kLabelHeight = 18;
inline constexpr int kMeterScaleWidth = 34;
inline constexpr int kCorner = 8;

inline constexpr float kFontTitle = 14.0f;
inline constexpr float kFontLabel = 12.0f;
inline constexpr float kFontValue = 15.0f;
inline constexpr float kFontBigValue = 30.0f;
inline constexpr float kFontSmall = 11.0f;

const juce::Colour kBgTop      (0xff2d3136u);
const juce::Colour kBgBottom   (0xff191c20u);
const juce::Colour kPanel      (0xff222529u);
const juce::Colour kPanelEdge  (0xff464b52u);
const juce::Colour kText       (0xffe4e4e0u);
const juce::Colour kTextDim    (0xff9a9da2u);
const juce::Colour kAmber      (0xffd6a85au);
const juce::Colour kGreen      (0xff7fd37au);
const juce::Colour kYellow     (0xffe2c45au);
const juce::Colour kRed        (0xffe05a5au);
const juce::Colour kMeterBg    (0xff101214u);
}

class AutoLevelLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AutoLevelLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;
    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
};

class HeaderComponent : public juce::Component
{
public:
    HeaderComponent(AutoLevelAudioProcessor& processor);
    void resized() override;
    void paint(juce::Graphics&) override;

private:
    AutoLevelAudioProcessor& processor;
    juce::TextButton presetButton { "Preset" };
    juce::TextButton abButton { "A/B" };
    juce::TextButton undoButton { "Deshacer" };
    juce::ToggleButton bypassButton { "BYPASS" };
    juce::Label versionLabel;

    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    juce::ValueTree snapshotA;
    juce::ValueTree snapshotB;
    bool isB = false;
};

class MeterComponent : public juce::Component
{
public:
    MeterComponent(const juce::String& title, bool isInput);
    void setValues(float levelDb, float peakDb, bool isLufs, bool clip);
    void paint(juce::Graphics&) override;

private:
    juce::String title;
    bool isInput = true;
    float levelDb = -100.0f;
    float peakDb = -100.0f;
    float peakHoldDb = -100.0f;
    int peakHoldTicks = 0;
    bool isLufs = true;
    bool clip = false;
};

class ObjetivoComponent : public juce::Component
{
public:
    ObjetivoComponent(AutoLevelAudioProcessor& processor);
    void resized() override;
    void paint(juce::Graphics&) override;
    void refresh();

private:
    AutoLevelAudioProcessor& processor;
    juce::Slider targetSlider;
    juce::Label valueLabel;
    juce::Label unitLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> targetAttachment;
};

class GananciaAplicadaComponent : public juce::Component
{
public:
    explicit GananciaAplicadaComponent(AutoLevelAudioProcessor& processor);
    void paint(juce::Graphics&) override;

private:
    AutoLevelAudioProcessor& processor;
};

class ControlesComponent : public juce::Component
{
public:
    ControlesComponent(AutoLevelAudioProcessor& processor);
    void resized() override;

private:
    AutoLevelAudioProcessor& processor;
    juce::ComboBox unitSelector;
    juce::ComboBox speedSelector;
    juce::ToggleButton fixButton { "Fijar" };
    juce::ToggleButton lookaheadButton { "Lookahead 3 s" };

    juce::Label unitLabel;
    juce::Label speedLabel;
    juce::Label fixLabel;
    juce::Label lookaheadLabel;

    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<ComboAttachment> unitAttachment;
    std::unique_ptr<ComboAttachment> speedAttachment;
    std::unique_ptr<ButtonAttachment> fixAttachment;
    std::unique_ptr<ButtonAttachment> lookaheadAttachment;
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

    AutoLevelAudioProcessor& audioProcessor;
    AutoLevelLookAndFeel lookAndFeel;

    HeaderComponent header;
    MeterComponent inputMeter;
    ObjetivoComponent objetivo;
    MeterComponent outputMeter;
    GananciaAplicadaComponent ganancia;
    ControlesComponent controles;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoLevelAudioProcessorEditor)
};
