#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include "PluginProcessor.h"

namespace shapes::ui
{
// Dimensiones nativas exactas de faceplate.png (16:9).
inline constexpr float kDesignWidth  = 1344.0f;
inline constexpr float kDesignHeight = 756.0f;

// Geometría de perillas en coordenadas nativas (1344x756).
inline constexpr float kTargetKnobCx = 290.0f;
inline constexpr float kTargetKnobCy = 290.0f;
inline constexpr float kTargetKnobRadius = 76.0f;

inline constexpr float kLookaheadKnobCx = 508.0f;
inline constexpr float kLookaheadKnobCy = 248.0f;
inline constexpr float kSmallKnobRadius = 44.0f;

inline constexpr float kSpeedKnobCx = 688.0f;
inline constexpr float kSpeedKnobCy = 248.0f;

inline constexpr float kKnobAssetFillRatio = 0.926f; // 1 / 1.08 (margen transparente del PNG)

// Barridos angulares (0 = arriba, horario +).
inline constexpr float kTargetStartAngle    = juce::MathConstants<float>::pi * 1.25f; // -135° (-40 dB)
inline constexpr float kTargetEndAngle      = juce::MathConstants<float>::pi * 2.75f; // +135° (-6 dB)
inline constexpr float kLookaheadStartAngle = -0.7330383f;                            // -42° (OFF)
inline constexpr float kLookaheadEndAngle   =  0.7330383f;                            // +42° (3 s)
inline constexpr float kSpeedStartAngle     = -juce::MathConstants<float>::halfPi;    // -90° (5 s)
inline constexpr float kSpeedEndAngle       =  juce::MathConstants<float>::halfPi;    // +90° (1 s)

// Rectángulos interiores medidos sobre faceplate.png.
inline constexpr float kVuDialX = 887.0f;
inline constexpr float kVuDialY = 216.0f;
inline constexpr float kVuDialW = 249.0f;
inline constexpr float kVuDialH = 126.0f;

inline constexpr float kAnalyzerX = 228.0f;
inline constexpr float kAnalyzerY = 474.0f;
inline constexpr float kAnalyzerW = 888.0f;
inline constexpr float kAnalyzerH = 186.0f;

// Paleta serigrafiada, botones y fósforo ámbar.
const juce::Colour kInk          (0xff1e1c18u);
const juce::Colour kInkDim       (0xff4a453bu);
const juce::Colour kPointer      (0xfff4efe2u);
const juce::Colour kVuRed        (0xffc92e24u);
const juce::Colour kAmberGlow    (0xffffbe55u);
const juce::Colour kAmberTrace   (0xffffb94eu);
const juce::Colour kCreamTrace   (0xffe6dcc2u);
const juce::Colour kGridLine     (0xff5a4a33u);
} // namespace shapes::ui

namespace shapes::ui
{

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();

    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;

private:
    juce::Image knobBaseImage;
};

class RackButton : public juce::Button
{
public:
    explicit RackButton(const juce::String& labelText);
    void setLit(bool shouldBeLit);
    bool isLit() const { return lit; }
    void paintButton(juce::Graphics&, bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override;

private:
    bool lit = false;
};

} // namespace shapes::ui

namespace shapes::autolevel
{

class AudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit AudioProcessorEditor(AudioProcessor&);
    ~AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;

    // Permite forzar un tick visual (lecturas + medidor + historial) en snapshots.
    void stepMetersAndRefresh();

private:
    void timerCallback() override;
    void drawTargetScale(juce::Graphics& g, float scale) const;
    void drawLookaheadScale(juce::Graphics& g, float scale) const;
    void drawSpeedScale(juce::Graphics& g, float scale) const;
    void drawControlBracket(juce::Graphics& g, float scale) const;
    void drawVuMeter(juce::Graphics& g, float scale) const;
    void drawAnalyzer(juce::Graphics& g, float scale) const;
    void drawVersionText(juce::Graphics& g, float scale) const;

    AudioProcessor& audioProcessor;
    shapes::ui::LookAndFeel lookAndFeel;

    juce::Image faceplateImage;

    juce::Slider targetSlider;
    juce::Slider lookaheadSlider;
    juce::Slider speedSlider;

    shapes::ui::RackButton fixButton  { "FIJAR" };
    shapes::ui::RackButton lufsButton { "LUFS" };
    shapes::ui::RackButton rmsButton  { "RMS" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> targetAttachment;
    std::unique_ptr<SliderAttachment> lookaheadAttachment;
    std::unique_ptr<SliderAttachment> speedAttachment;
    std::unique_ptr<ButtonAttachment> fixAttachment;
    std::unique_ptr<juce::ParameterAttachment> unitAttachment;

    // Balística del vúmetro de GANANCIA.
    float displayedGainDb = 0.0f;

    // Historial del analizador (240 puntos ≈ 12 s a 20 Hz).
    static constexpr int kHistorySize = 240;
    std::array<float, kHistorySize> outputHistoryDb {};
    std::array<float, kHistorySize> inputHistoryDb {};
    int historyWriteIndex = 0;
    bool historyFilled = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioProcessorEditor)
};

} // namespace shapes::autolevel
