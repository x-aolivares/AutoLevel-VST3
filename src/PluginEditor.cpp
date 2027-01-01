#include "PluginEditor.h"

namespace
{
const juce::Colour kBgTop      (0xff2d, 0x31, 0x36);
const juce::Colour kBgBottom   (0xff19, 0x1c, 0x20);
const juce::Colour kPanel      (0xff22, 0x25, 0x29);
const juce::Colour kPanelEdge  (0xff46, 0x4b, 0x52);
const juce::Colour kText       (0xffe4, 0xe4, 0xe0);
const juce::Colour kTextDim    (0xff9a, 0x9d, 0xa2);
const juce::Colour kAmber      (0xffd6, 0xa8, 0x5a);
const juce::Colour kGreen      (0xff7f, 0xd3, 0x7a);
const juce::Colour kRed        (0xffe0, 0x5a, 0x5a);
const juce::Colour kMeterBg    (0xff10, 0x12, 0x14);
}

AutoLevelLookAndFeel::AutoLevelLookAndFeel()
{
    setColour(juce::Label::textColourId, kText);
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff1f2226));
    setColour(juce::ComboBox::textColourId, kText);
    setColour(juce::ComboBox::outlineColourId, kPanelEdge);
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff1f2226));
    setColour(juce::PopupMenu::textColourId, kText);
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a2e33));
    setColour(juce::TextButton::textColourOffId, kText);
}

void AutoLevelLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float>((float) x, (float) y, (float) width, (float) height).reduced(6.0f);
    auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centre = bounds.getCentre();

    // sombra
    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.fillEllipse(centre.x - radius + 2.0f, centre.y - radius + 3.0f, radius * 2.0f, radius * 2.0f);

    // cuerpo metálico
    juce::ColourGradient body(kBgTop.brighter(0.15f), centre.x, centre.y - radius,
                               kBgBottom.darker(0.2f), centre.x, centre.y + radius, false);
    g.setGradientFill(body);
    g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    g.setColour(kPanelEdge);
    g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);

    // anillo interior
    auto inner = radius * 0.78f;
    g.setColour(juce::Colour(0xff14171a));
    g.fillEllipse(centre.x - inner, centre.y - inner, inner * 2.0f, inner * 2.0f);
    g.setColour(kPanelEdge.withAlpha(0.7f));
    g.drawEllipse(centre.x - inner, centre.y - inner, inner * 2.0f, inner * 2.0f, 1.0f);

    // arco de valor
    auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    juce::Path arc;
    arc.addCentredArc(centre.x, centre.y, radius * 0.9f, radius * 0.9f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(kAmber);
    g.strokePath(arc, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // indicador
    juce::Path pointer;
    auto pointerLength = inner * 0.72f;
    auto pointerThickness = 3.0f;
    pointer.addRoundedRectangle(-pointerThickness * 0.5f, -pointerLength, pointerThickness, pointerLength * 0.55f, 1.5f);
    g.setColour(kAmber);
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));

    g.setColour(kAmber.withAlpha(0.9f));
    g.fillEllipse(centre.x - 4.0f, centre.y - 4.0f, 8.0f, 8.0f);
}

void AutoLevelLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                        int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0, 0, (float) width, (float) height);
    g.setColour(juce::Colour(0xff1f2226));
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(kPanelEdge);
    g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

    juce::Path arrow;
    auto cx = (float) width - 14.0f;
    auto cy = (float) height * 0.5f;
    arrow.addTriangle(cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour(kTextDim);
    g.fillPath(arrow);
    (void) box;
}

void AutoLevelLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                            bool, bool)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(2.0f);
    const bool on = button.getToggleState();

    g.setColour(on ? juce::Colour(0xff3a2f1a) : juce::Colour(0xff1f2226));
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(on ? kAmber : kPanelEdge);
    g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

    // luz de estado
    auto light = juce::Rectangle<float>(bounds.getX() + 8.0f, bounds.getCentreY() - 4.0f, 8.0f, 8.0f);
    g.setColour(on ? kAmber : juce::Colour(0xff3a3a3a));
    g.fillEllipse(light);
    g.setColour(juce::Colours::black.withAlpha(0.4f));
    g.drawEllipse(light, 0.8f);

    g.setColour(on ? kAmber : kText);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText(button.getButtonText(), bounds.withTrimmedLeft(20.0f).reduced(4.0f, 0), juce::Justification::centredLeft);
}

AutoLevelAudioProcessorEditor::AutoLevelAudioProcessorEditor(AutoLevelAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    setLookAndFeel(&lookAndFeel);
    setSize(920, 520);
    setResizable(true, true);
    setResizeLimits(760, 440, 1400, 800);

    targetSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    targetSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    targetSlider.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                                     juce::MathConstants<float>::pi * 2.8f, true);
    targetSlider.setColour(juce::Slider::rotarySliderFillColourId, kAmber);
    addAndMakeVisible(targetSlider);

    targetValueLabel.setJustificationType(juce::Justification::centred);
    targetValueLabel.setColour(juce::Label::textColourId, kAmber);
    targetValueLabel.setFont(juce::FontOptions(28.0f, juce::Font::bold));
    addAndMakeVisible(targetValueLabel);

    targetUnitLabel.setJustificationType(juce::Justification::centred);
    targetUnitLabel.setColour(juce::Label::textColourId, kTextDim);
    targetUnitLabel.setFont(juce::FontOptions(14.0f));
    addAndMakeVisible(targetUnitLabel);

    unitSelector.addItem("LUFS", 1);
    unitSelector.addItem("RMS", 2);
    addAndMakeVisible(unitSelector);

    speedSelector.addItem("Lenta (5 s)", 1);
    speedSelector.addItem("Media (3 s)", 2);
    speedSelector.addItem("Rapida (1 s)", 3);
    addAndMakeVisible(speedSelector);

    fixButton.setButtonText("Fijar");
    addAndMakeVisible(fixButton);

    lookaheadButton.setButtonText("Lookahead 3 s");
    addAndMakeVisible(lookaheadButton);

    auto styleButton = [](juce::TextButton& b, bool accent = false)
    {
        b.setColour(juce::TextButton::buttonColourId, accent ? juce::Colour(0xff3a2a1a) : juce::Colour(0xff2a2e33));
        b.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff4a3a24));
        b.setColour(juce::TextButton::textColourOffId, accent ? kAmber : kText);
        b.setColour(juce::ComboBox::outlineColourId, kPanelEdge);
    };
    styleButton(presetButton);
    styleButton(abButton);
    styleButton(undoButton);
    bypassButton.setColour(juce::ToggleButton::textColourId, kText);
    bypassButton.setColour(juce::ToggleButton::tickColourId, kAmber);
    addAndMakeVisible(presetButton);
    addAndMakeVisible(abButton);
    addAndMakeVisible(undoButton);
    addAndMakeVisible(bypassButton);

    presetButton.onClick = [this]
    {
        juce::PopupMenu menu;
        menu.addItem(1, "Guardar estado actual (slot A)");
        menu.addItem(2, "Guardar estado actual (slot B)");
        menu.addSeparator();
        menu.addItem(3, "Cargar slot A", snapshotA.isValid());
        menu.addItem(4, "Cargar slot B", snapshotB.isValid());
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetButton),
            [this](int result)
            {
                auto state = audioProcessor.getParameters().copyState();
                if (result == 1) snapshotA = state.createCopy();
                if (result == 2) snapshotB = state.createCopy();
                if (result == 3 && snapshotA.isValid()) audioProcessor.getParameters().replaceState(snapshotA.createCopy());
                if (result == 4 && snapshotB.isValid()) audioProcessor.getParameters().replaceState(snapshotB.createCopy());
            });
    };

    abButton.onClick = [this]
    {
        auto current = audioProcessor.getParameters().copyState();
        if (!isB)
        {
            snapshotA = current.createCopy();
            if (snapshotB.isValid())
                audioProcessor.getParameters().replaceState(snapshotB.createCopy());
            isB = true;
        }
        else
        {
            snapshotB = current.createCopy();
            if (snapshotA.isValid())
                audioProcessor.getParameters().replaceState(snapshotA.createCopy());
            isB = false;
        }
        abButton.setButtonText(isB ? "B" : "A/B");
    };

    undoButton.onClick = [this]
    {
        audioProcessor.getParameters().undoManager.undo();
    };

    bypassButton.onClick = [this]
    {
        // Bypass de host VST3 no siempre expuesto como parámetro; este botón es visual/placeholder.
        // El bypass real se usa desde el host (requisito: salida idéntica a entrada).
        bypassButton.setToggleState(!bypassButton.getToggleState(), juce::dontSendNotification);
    };

    versionLabel.setText("v" AUTOLEVEL_VERSION, juce::dontSendNotification);
    versionLabel.setJustificationType(juce::Justification::centredRight);
    versionLabel.setColour(juce::Label::textColourId, kTextDim.withAlpha(0.7f));
    addAndMakeVisible(versionLabel);

    auto& params = audioProcessor.getParameters();
    targetAttachment = std::make_unique<SliderAttachment>(params, AutoLevelAudioProcessor::targetParamId, targetSlider);
    unitAttachment = std::make_unique<ComboAttachment>(params, AutoLevelAudioProcessor::unitParamId, unitSelector);
    speedAttachment = std::make_unique<ComboAttachment>(params, AutoLevelAudioProcessor::speedParamId, speedSelector);
    fixAttachment = std::make_unique<ButtonAttachment>(params, AutoLevelAudioProcessor::fixParamId, fixButton);
    lookaheadAttachment = std::make_unique<ButtonAttachment>(params, AutoLevelAudioProcessor::lookaheadParamId, lookaheadButton);
    bypassAttachment = std::make_unique<ButtonAttachment>(params, AutoLevelAudioProcessor::bypassParamId, bypassButton);

    startTimerHz(15);
    updateDisplays();
}

AutoLevelAudioProcessorEditor::~AutoLevelAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void AutoLevelAudioProcessorEditor::timerCallback()
{
    updateDisplays();
    repaint();
}

juce::String AutoLevelAudioProcessorEditor::formatLevel(float value, bool isLufs)
{
    if (value <= -99.0f)
        return "-inf";
    return juce::String(value, 1, false) + (isLufs ? " LUFS" : " dBFS");
}

float AutoLevelAudioProcessorEditor::levelToMeterPos(float db)
{
    // -60..0 dB mapeado a 0..1
    const float clamped = juce::jlimit(-60.0f, 6.0f, db);
    return (clamped + 60.0f) / 66.0f;
}

void AutoLevelAudioProcessorEditor::updateDisplays()
{
    const bool isLufs = (unitSelector.getSelectedId() == 1);
    const float target = (float) targetSlider.getValue();
    targetValueLabel.setText(juce::String(target, 1, false), juce::dontSendNotification);
    targetUnitLabel.setText(isLufs ? "LUFS" : "dBFS (RMS)", juce::dontSendNotification);
}

void AutoLevelAudioProcessorEditor::drawMetalBackground(juce::Graphics& g, juce::Rectangle<float> area)
{
    juce::ColourGradient grad(kBgTop, area.getX(), area.getY(), kBgBottom, area.getX(), area.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(area, 10.0f);

    // textura sutil
    g.setColour(juce::Colours::white.withAlpha(0.02f));
    for (float y = area.getY(); y < area.getBottom(); y += 4.0f)
        g.drawHorizontalLine((int) y, area.getX() + 2.0f, area.getRight() - 2.0f);

    g.setColour(kPanelEdge.withAlpha(0.6f));
    g.drawRoundedRectangle(area.reduced(0.5f), 10.0f, 1.0f);
}

void AutoLevelAudioProcessorEditor::drawTopBar(juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setColour(juce::Colour(0xff202327));
    g.fillRoundedRectangle(area, 6.0f);
    g.setColour(kPanelEdge.withAlpha(0.5f));
    g.drawRoundedRectangle(area.reduced(0.5f), 6.0f, 1.0f);
}

void AutoLevelAudioProcessorEditor::drawMeter(juce::Graphics& g, juce::Rectangle<float> area,
                                              float levelDb, const juce::String& label, const juce::String& valueText)
{
    auto labelArea = area.removeFromTop(20.0f);
    auto valueArea = area.removeFromBottom(20.0f);
    auto bar = area.reduced(10.0f, 4.0f);

    g.setColour(kTextDim);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText(label, labelArea, juce::Justification::centred);

    g.setColour(kMeterBg);
    g.fillRoundedRectangle(bar, 4.0f);
    g.setColour(kPanelEdge.withAlpha(0.6f));
    g.drawRoundedRectangle(bar, 4.0f, 1.0f);

    const float pos = levelToMeterPos(levelDb);
    auto fill = bar.withTrimmedTop(bar.getHeight() * (1.0f - pos));
    juce::ColourGradient fillGrad(kRed, fill.getX(), bar.getY(), kGreen, fill.getX(), bar.getBottom(), false);
    g.setGradientFill(fillGrad);
    g.fillRoundedRectangle(fill.reduced(2.0f), 3.0f);

    // marcas
    g.setColour(kTextDim.withAlpha(0.35f));
    for (int db = -60; db <= 0; db += 6)
    {
        const float y = bar.getBottom() - (db + 60.0f) / 66.0f * bar.getHeight();
        g.drawHorizontalLine((int) y, bar.getX(), bar.getX() + 4.0f);
        g.drawHorizontalLine((int) y, bar.getRight() - 4.0f, bar.getRight());
    }

    g.setColour(kText);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(valueText, valueArea, juce::Justification::centred);
}

void AutoLevelAudioProcessorEditor::drawGainBar(juce::Graphics& g, juce::Rectangle<float> area)
{
    auto title = area.removeFromTop(22.0f);
    auto valueArea = area.removeFromBottom(24.0f);
    auto bar = area.reduced(20.0f, 8.0f);

    const float gainDb = audioProcessor.getAppliedGainDb();
    const bool fixed = audioProcessor.isFixEnabled();

    g.setColour(kTextDim);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText("GANANCIA APLICADA", title, juce::Justification::centred);

    g.setColour(kMeterBg);
    g.fillRoundedRectangle(bar, 4.0f);
    g.setColour(kPanelEdge.withAlpha(0.6f));
    g.drawRoundedRectangle(bar, 4.0f, 1.0f);

    // centro (0 dB)
    const float centreX = bar.getCentreX();
    g.setColour(kText.withAlpha(0.5f));
    g.drawVerticalLine((int) centreX, bar.getY(), bar.getBottom());

    // marcas
    g.setColour(kTextDim.withAlpha(0.5f));
    g.setFont(juce::FontOptions(11.0f));
    for (int db = -24; db <= 24; db += 6)
    {
        const float x = juce::jmap((float) db, -24.0f, 24.0f, bar.getX(), bar.getRight());
        g.drawVerticalLine((int) x, bar.getBottom(), bar.getBottom() + 4.0f);
        g.drawText(juce::String(db), (int) x - 14, (int) bar.getBottom() + 4, 28, 14, juce::Justification::centredTop);
    }

    // valor
    const float clamped = juce::jlimit(-24.0f, 24.0f, gainDb);
    const float x = juce::jmap(clamped, -24.0f, 24.0f, bar.getX(), bar.getRight());
    auto fill = juce::Rectangle<float>(juce::jmin(centreX, x), bar.getY() + 3.0f, std::abs(x - centreX), bar.getHeight() - 6.0f);
    g.setColour(fixed ? kAmber : juce::Colour(0xff7fb2d6));
    g.fillRoundedRectangle(fill, 3.0f);

    g.setColour(kText);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    juce::String text = (gainDb >= 0.0f ? "+" : "") + juce::String(gainDb, 2, false) + " dB";
    if (fixed) text += "  [FIJADO]";
    g.drawText(text, valueArea, juce::Justification::centred);
}

void AutoLevelAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.fillAll(juce::Colour(0xff111315));
    drawMetalBackground(g, bounds.reduced(8.0f));

    auto area = bounds.reduced(20.0f);

    // top bar
    auto top = area.removeFromTop(44.0f);
    drawTopBar(g, top);

    area.removeFromTop(10.0f);

    // main row
    auto main = area.removeFromTop(juce::jmax(220.0f, area.getHeight() * 0.55f));
    auto left = main.removeFromLeft(main.getWidth() * 0.22f);
    auto right = main.removeFromRight(main.getWidth() * 0.28f);
    auto centre = main;

    const bool isLufs = (unitSelector.getSelectedId() == 1);
    const float inLevel = isLufs ? audioProcessor.getInputLufs() : audioProcessor.getInputRms();
    const float outLevel = isLufs ? audioProcessor.getOutputLufs() : audioProcessor.getOutputRms();
    const float inPeak = audioProcessor.getInputPeakDbfs();
    const float outPeak = audioProcessor.getOutputPeakDbfs();

    drawMeter(g, left.reduced(8.0f), inLevel, "ENTRADA", formatLevel(inLevel, isLufs));

    // centro: objetivo
    auto centreArea = centre.reduced(10.0f);
    g.setColour(kTextDim);
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.drawText("OBJETIVO", centreArea.removeFromTop(24.0f), juce::Justification::centred);

    // el slider y labels se posicionan en resized; aquí dibujamos valor/etiqueta
    auto knobArea = centreArea.removeFromTop(centreArea.getHeight() * 0.62f);

    // zona inferior del centro para valor (ya hay labels)
    g.setColour(kTextDim);
    // pico abajo a la derecha del centro
    auto peakArea = centreArea.removeFromBottom(28.0f);
    const bool outClip = outPeak > 0.0f;
    const bool inClip = inPeak > 0.0f;
    g.setColour((outClip || inClip) ? kRed : kTextDim);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    juce::String peakText = "Pico IN: " + (inPeak <= -99.0f ? juce::String("-inf") : juce::String(inPeak, 1) + " dBFS")
                          + "   |   Pico OUT: " + (outPeak <= -99.0f ? juce::String("-inf") : juce::String(outPeak, 1) + " dBFS");
    if (outClip || inClip) peakText += "   ▲ CLIP";
    g.drawText(peakText, peakArea, juce::Justification::centred);

    drawMeter(g, right.reduced(8.0f), outLevel, "SALIDA", formatLevel(outLevel, isLufs));

    // gain bar
    area.removeFromTop(8.0f);
    auto gainArea = area.removeFromTop(90.0f);
    drawGainBar(g, gainArea.reduced(10.0f, 0.0f));

    // bottom labels
    auto bottom = area.removeFromBottom(54.0f);
    g.setColour(kTextDim);
    g.setFont(juce::FontOptions(12.0f));
    g.drawText("Unidad", bottom.removeFromLeft(70).withHeight(20).withY(bottom.getY()), juce::Justification::centredLeft);
}

void AutoLevelAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().toFloat().reduced(20.0f);
    auto top = bounds.removeFromTop(44.0f).reduced(8.0f, 6.0f);

    presetButton.setBounds(top.removeFromLeft(80).toNearestInt());
    top.removeFromLeft(6);
    abButton.setBounds(top.removeFromLeft(50).toNearestInt());
    top.removeFromLeft(6);
    undoButton.setBounds(top.removeFromLeft(80).toNearestInt());
    bypassButton.setBounds(top.removeFromRight(90).toNearestInt());
    versionLabel.setBounds(top.removeFromRight(70).toNearestInt());

    bounds.removeFromTop(10.0f);
    auto main = bounds.removeFromTop(juce::jmax(220.0f, bounds.getHeight() * 0.55f));
    auto left = main.removeFromLeft(main.getWidth() * 0.22f);
    auto right = main.removeFromRight(main.getWidth() * 0.28f);
    auto centre = main.reduced(10.0f);

    (void) left; (void) right;

    centre.removeFromTop(24.0f); // "OBJETIVO"
    auto knobArea = centre.removeFromTop(centre.getHeight() * 0.62f);
    auto knobSize = juce::jmin(knobArea.getWidth(), knobArea.getHeight()) * 0.82f;
    targetSlider.setBounds(juce::Rectangle<float>(knobArea.getCentreX() - knobSize / 2.0f,
                                                  knobArea.getCentreY() - knobSize / 2.0f,
                                                  knobSize, knobSize).toNearestInt());

    targetValueLabel.setBounds(centre.removeFromTop(34.0f).toNearestInt());
    targetUnitLabel.setBounds(centre.removeFromTop(20.0f).toNearestInt());
    centre.removeFromBottom(28.0f); // peak line

    bounds.removeFromTop(8.0f);
    bounds.removeFromTop(90.0f); // gain bar

    auto bottom = bounds.removeFromBottom(54.0f).reduced(6.0f, 10.0f);
    auto unitArea = bottom.removeFromLeft(140.0f);
    unitSelector.setBounds(unitArea.removeFromBottom(28).toNearestInt());
    bottom.removeFromLeft(16);
    auto speedArea = bottom.removeFromLeft(180.0f);
    speedSelector.setBounds(speedArea.removeFromBottom(28).toNearestInt());
    bottom.removeFromLeft(16);
    fixButton.setBounds(bottom.removeFromLeft(100.0f).removeFromBottom(28).toNearestInt());
    bottom.removeFromLeft(16);
    lookaheadButton.setBounds(bottom.removeFromLeft(140.0f).removeFromBottom(28).toNearestInt());
}
