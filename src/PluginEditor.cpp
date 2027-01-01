#include "PluginEditor.h"

AutoLevelLookAndFeel::AutoLevelLookAndFeel()
{
    setColour(juce::Label::textColourId, Ui::kText);
    setColour(juce::ComboBox::backgroundColourId, Ui::kPanel);
    setColour(juce::ComboBox::textColourId, Ui::kText);
    setColour(juce::ComboBox::outlineColourId, Ui::kPanelEdge);
    setColour(juce::PopupMenu::backgroundColourId, Ui::kPanel);
    setColour(juce::PopupMenu::textColourId, Ui::kText);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Ui::kAmber.withAlpha(0.25f));
    setColour(juce::TextButton::buttonColourId, Ui::kPanel);
    setColour(juce::TextButton::textColourOffId, Ui::kText);
}

void AutoLevelLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float>((float) x, (float) y, (float) width, (float) height).reduced(6.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();

    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.fillEllipse(centre.x - radius + 2.0f, centre.y - radius + 3.0f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient body(Ui::kBgTop.brighter(0.15f), centre.x, centre.y - radius,
                               Ui::kBgBottom.darker(0.2f), centre.x, centre.y + radius, false);
    g.setGradientFill(body);
    g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour(Ui::kPanelEdge);
    g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);

    const float inner = radius * 0.78f;
    g.setColour(Ui::kMeterBg);
    g.fillEllipse(centre.x - inner, centre.y - inner, inner * 2.0f, inner * 2.0f);
    g.setColour(Ui::kPanelEdge.withAlpha(0.7f));
    g.drawEllipse(centre.x - inner, centre.y - inner, inner * 2.0f, inner * 2.0f, 1.0f);

    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    juce::Path arc;
    arc.addCentredArc(centre.x, centre.y, radius * 0.9f, radius * 0.9f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(Ui::kAmber);
    g.strokePath(arc, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    const float pointerLength = inner * 0.72f;
    pointer.addRoundedRectangle(-1.5f, -pointerLength, 3.0f, pointerLength * 0.55f, 1.5f);
    g.setColour(Ui::kAmber);
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.fillEllipse(centre.x - 4.0f, centre.y - 4.0f, 8.0f, 8.0f);
}

void AutoLevelLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                        int, int, int, int, juce::ComboBox&)
{
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, (float) width, (float) height);
    g.setColour(Ui::kPanel);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(Ui::kPanelEdge);
    g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

    juce::Path arrow;
    const float cx = (float) width - 14.0f;
    const float cy = (float) height * 0.5f;
    arrow.addTriangle(cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour(Ui::kTextDim);
    g.fillPath(arrow);
}

void AutoLevelLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool, bool)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(2.0f);
    const bool on = button.getToggleState();
    g.setColour(on ? Ui::kAmber.withAlpha(0.15f) : Ui::kPanel);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(on ? Ui::kAmber : Ui::kPanelEdge);
    g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

    auto light = juce::Rectangle<float>(bounds.getX() + 8.0f, bounds.getCentreY() - 4.0f, 8.0f, 8.0f);
    g.setColour(on ? Ui::kAmber : juce::Colour(0xff3a3a3au));
    g.fillEllipse(light);

    g.setColour(on ? Ui::kAmber : Ui::kText);
    g.setFont(juce::FontOptions(Ui::kFontLabel, juce::Font::bold));
    g.drawText(button.getButtonText(), bounds.withTrimmedLeft(20.0f).reduced(4.0f, 0.0f), juce::Justification::centredLeft);
}

// Header
HeaderComponent::HeaderComponent(AutoLevelAudioProcessor& p) : processor(p)
{
    auto style = [](juce::TextButton& b)
    {
        b.setColour(juce::TextButton::buttonColourId, Ui::kPanel);
        b.setColour(juce::TextButton::textColourOffId, Ui::kText);
    };
    style(presetButton); style(abButton); style(undoButton);
    addAndMakeVisible(presetButton);
    addAndMakeVisible(abButton);
    addAndMakeVisible(undoButton);
    addAndMakeVisible(bypassButton);

    versionLabel.setText("v" AUTOLEVEL_VERSION, juce::dontSendNotification);
    versionLabel.setJustificationType(juce::Justification::centredRight);
    versionLabel.setColour(juce::Label::textColourId, Ui::kTextDim);
    versionLabel.setFont(juce::FontOptions(Ui::kFontSmall));
    addAndMakeVisible(versionLabel);

    bypassAttachment = std::make_unique<ButtonAttachment>(processor.getParameters(), AutoLevelAudioProcessor::bypassParamId, bypassButton);

    presetButton.onClick = [this]
    {
        juce::PopupMenu menu;
        menu.addItem(1, "Guardar estado (slot A)");
        menu.addItem(2, "Guardar estado (slot B)");
        menu.addSeparator();
        menu.addItem(3, "Cargar slot A", snapshotA.isValid());
        menu.addItem(4, "Cargar slot B", snapshotB.isValid());
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&presetButton), [this](int r)
        {
            auto state = processor.getParameters().copyState();
            if (r == 1) snapshotA = state.createCopy();
            if (r == 2) snapshotB = state.createCopy();
            if (r == 3 && snapshotA.isValid()) processor.getParameters().replaceState(snapshotA.createCopy());
            if (r == 4 && snapshotB.isValid()) processor.getParameters().replaceState(snapshotB.createCopy());
        });
    };

    abButton.onClick = [this]
    {
        auto current = processor.getParameters().copyState();
        if (!isB) { snapshotA = current.createCopy(); if (snapshotB.isValid()) processor.getParameters().replaceState(snapshotB.createCopy()); isB = true; abButton.setButtonText("B"); }
        else      { snapshotB = current.createCopy(); if (snapshotA.isValid()) processor.getParameters().replaceState(snapshotA.createCopy()); isB = false; abButton.setButtonText("A/B"); }
    };

    undoButton.onClick = [this] { if (auto* um = processor.getParameters().undoManager) um->undo(); };
}

void HeaderComponent::paint(juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff202327u));
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(Ui::kPanelEdge.withAlpha(0.6f));
    g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.0f);
}

void HeaderComponent::resized()
{
    auto r = getLocalBounds().reduced(8, 6);
    const int h = juce::jmax(Ui::kMinControlHeight, r.getHeight());
    presetButton.setBounds(r.removeFromLeft(90).withHeight(h));
    r.removeFromLeft(Ui::kGap);
    abButton.setBounds(r.removeFromLeft(52).withHeight(h));
    r.removeFromLeft(Ui::kGap);
    undoButton.setBounds(r.removeFromLeft(90).withHeight(h));
    bypassButton.setBounds(r.removeFromRight(100).withHeight(h));
    r.removeFromRight(Ui::kGap);
    versionLabel.setBounds(r.removeFromRight(60));
}

// Meter
MeterComponent::MeterComponent(const juce::String& t, bool input) : title(t), isInput(input) {}

void MeterComponent::setValues(float level, float peak, bool lufs, bool c)
{
    levelDb = level;
    peakDb = peak;
    isLufs = lufs;
    clip = c;
    if (peakDb > peakHoldDb) { peakHoldDb = peakDb; peakHoldTicks = 30; }
    else if (peakHoldTicks > 0) --peakHoldTicks;
    else peakHoldDb = juce::jmax(peakHoldDb - 1.0f, peakDb);
}

void MeterComponent::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced(6.0f);
    g.setColour(Ui::kPanel);
    g.fillRoundedRectangle(area, 6.0f);
    g.setColour(Ui::kPanelEdge.withAlpha(0.5f));
    g.drawRoundedRectangle(area, 6.0f, 1.0f);

    area = area.reduced(8.0f);
    auto titleArea = area.removeFromTop(Ui::kLabelHeight);
    auto valueArea = area.removeFromBottom(Ui::kLabelHeight + 4.0f);
    auto clipArea = valueArea.removeFromTop(0.0f); // no
    (void) clipArea;
    auto meterArea = area.reduced(2.0f, 4.0f);

    g.setColour(Ui::kTextDim);
    g.setFont(juce::FontOptions(Ui::kFontLabel, juce::Font::bold));
    g.drawText(title, titleArea, juce::Justification::centred);

    // escala + barra
    auto scaleArea = meterArea.removeFromLeft(Ui::kMeterScaleWidth);
    auto bar = meterArea.reduced(4.0f, 0.0f);

    g.setColour(Ui::kMeterBg);
    g.fillRoundedRectangle(bar, 4.0f);
    g.setColour(Ui::kPanelEdge.withAlpha(0.6f));
    g.drawRoundedRectangle(bar, 4.0f, 1.0f);

    auto dbToY = [&](float db)
    {
        const float clamped = juce::jlimit(-60.0f, 6.0f, db);
        return juce::jmap(clamped, -60.0f, 6.0f, bar.getBottom(), bar.getY());
    };

    // escala numérica
    g.setColour(Ui::kTextDim);
    g.setFont(juce::FontOptions(Ui::kFontSmall));
    for (int db = -60; db <= 6; db += 6)
    {
        const float y = dbToY((float) db);
        g.drawText(juce::String(db), scaleArea.withY(y - 6.0f).withHeight(12.0f), juce::Justification::centredRight);
        g.drawHorizontalLine((int) y, bar.getX(), bar.getX() + 3.0f);
        g.drawHorizontalLine((int) y, bar.getRight() - 3.0f, bar.getRight());
    }

    // relleno
    const float yLevel = dbToY(levelDb);
    auto fill = juce::Rectangle<float>(bar.getX() + 2.0f, yLevel, bar.getWidth() - 4.0f, bar.getBottom() - yLevel - 2.0f);
    if (fill.getHeight() > 0.0f)
    {
        juce::ColourGradient fg(Ui::kRed, bar.getX(), bar.getY(), Ui::kGreen, bar.getX(), bar.getBottom(), false);
        g.setGradientFill(fg);
        g.fillRoundedRectangle(fill, 3.0f);
    }

    // peak hold
    if (peakHoldDb > -99.0f)
    {
        const float yPeak = dbToY(peakHoldDb);
        g.setColour(peakHoldDb > 0.0f ? Ui::kRed : Ui::kAmber);
        g.fillRect(bar.getX() + 2.0f, yPeak - 1.0f, bar.getWidth() - 4.0f, 2.0f);
    }

    // valor + clip
    auto valRow = valueArea;
    g.setFont(juce::FontOptions(Ui::kFontValue, juce::Font::bold));
    g.setColour(Ui::kText);
    juce::String valueText = (levelDb <= -99.0f) ? "-inf" : juce::String(levelDb, 1) + (isLufs ? " LUFS" : " dBFS");
    g.drawText(valueText, valRow.removeFromTop(Ui::kLabelHeight + 2.0f), juce::Justification::centred);

    g.setFont(juce::FontOptions(Ui::kFontSmall));
    g.setColour(clip ? Ui::kRed : Ui::kTextDim);
    juce::String peakText = "Pico " + ((peakDb <= -99.0f) ? juce::String("-inf") : juce::String(peakDb, 1) + " dBFS");
    if (clip) peakText += "  CLIP";
    g.drawText(peakText, valRow, juce::Justification::centred);
}

// Objetivo
ObjetivoComponent::ObjetivoComponent(AutoLevelAudioProcessor& p) : processor(p)
{
    targetSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    targetSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    targetSlider.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                                     juce::MathConstants<float>::pi * 2.8f, true);
    addAndMakeVisible(targetSlider);

    valueLabel.setJustificationType(juce::Justification::centred);
    valueLabel.setColour(juce::Label::textColourId, Ui::kAmber);
    valueLabel.setFont(juce::FontOptions(Ui::kFontBigValue, juce::Font::bold));
    addAndMakeVisible(valueLabel);

    unitLabel.setJustificationType(juce::Justification::centred);
    unitLabel.setColour(juce::Label::textColourId, Ui::kTextDim);
    unitLabel.setFont(juce::FontOptions(Ui::kFontLabel));
    addAndMakeVisible(unitLabel);

    targetAttachment = std::make_unique<SliderAttachment>(processor.getParameters(), AutoLevelAudioProcessor::targetParamId, targetSlider);
}

void ObjetivoComponent::refresh()
{
    const bool isLufs = ((int) processor.getParameters().getRawParameterValue(AutoLevelAudioProcessor::unitParamId)->load() == 0);
    valueLabel.setText(juce::String((float) targetSlider.getValue(), 1), juce::dontSendNotification);
    unitLabel.setText(isLufs ? "LUFS objetivo" : "dBFS objetivo", juce::dontSendNotification);
}

void ObjetivoComponent::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced(6.0f);
    g.setColour(Ui::kPanel);
    g.fillRoundedRectangle(area, 6.0f);
    g.setColour(Ui::kPanelEdge.withAlpha(0.5f));
    g.drawRoundedRectangle(area, 6.0f, 1.0f);

    auto title = area.reduced(8.0f).removeFromTop(Ui::kLabelHeight);
    g.setColour(Ui::kTextDim);
    g.setFont(juce::FontOptions(Ui::kFontLabel, juce::Font::bold));
    g.drawText("OBJETIVO", title, juce::Justification::centred);
}

void ObjetivoComponent::resized()
{
    auto area = getLocalBounds().reduced(14);
    area.removeFromTop(Ui::kLabelHeight + 6); // title
    auto valueArea = area.removeFromBottom((int) Ui::kFontBigValue + (int) Ui::kLabelHeight + 10);
    const int knobSize = juce::jmax(80, juce::jmin(area.getWidth(), area.getHeight()) - 8);
    targetSlider.setBounds(area.withSizeKeepingCentre(knobSize, knobSize));

    valueLabel.setBounds(valueArea.removeFromTop((int) Ui::kFontBigValue + 4));
    unitLabel.setBounds(valueArea);
}

// Ganancia
GananciaAplicadaComponent::GananciaAplicadaComponent(AutoLevelAudioProcessor& p) : processor(p) {}

void GananciaAplicadaComponent::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced(6.0f);
    g.setColour(Ui::kPanel);
    g.fillRoundedRectangle(area, 6.0f);
    g.setColour(Ui::kPanelEdge.withAlpha(0.5f));
    g.drawRoundedRectangle(area, 6.0f, 1.0f);

    area = area.reduced(12.0f);
    auto title = area.removeFromTop(Ui::kLabelHeight);
    auto valueArea = area.removeFromBottom(Ui::kLabelHeight + 6.0f);
    auto scaleBottom = area.removeFromBottom(16.0f);
    auto bar = area.reduced(10.0f, 6.0f);

    const float gainDb = processor.getAppliedGainDb();
    const bool fixed = processor.isFixEnabled();

    g.setColour(Ui::kTextDim);
    g.setFont(juce::FontOptions(Ui::kFontLabel, juce::Font::bold));
    g.drawText("GANANCIA APLICADA", title, juce::Justification::centred);

    g.setColour(Ui::kMeterBg);
    g.fillRoundedRectangle(bar, 4.0f);
    g.setColour(Ui::kPanelEdge.withAlpha(0.6f));
    g.drawRoundedRectangle(bar, 4.0f, 1.0f);

    const float centreX = bar.getCentreX();
    g.setColour(Ui::kText.withAlpha(0.5f));
    g.drawVerticalLine((int) centreX, bar.getY(), bar.getBottom());

    const float clamped = juce::jlimit(-24.0f, 24.0f, gainDb);
    const float x = juce::jmap(clamped, -24.0f, 24.0f, bar.getX(), bar.getRight());
    auto fill = juce::Rectangle<float>(juce::jmin(centreX, x), bar.getY() + 3.0f, std::fabs(x - centreX), bar.getHeight() - 6.0f);
    g.setColour(fixed ? Ui::kAmber : juce::Colour(0xff7fb2d6u));
    if (fill.getWidth() > 0.0f) g.fillRoundedRectangle(fill, 3.0f);

    // escala
    g.setColour(Ui::kTextDim);
    g.setFont(juce::FontOptions(Ui::kFontSmall));
    for (int db = -24; db <= 24; db += 6)
    {
        const float tx = juce::jmap((float) db, -24.0f, 24.0f, bar.getX(), bar.getRight());
        g.drawVerticalLine((int) tx, bar.getBottom(), bar.getBottom() + 3.0f);
        g.drawText(juce::String(db), (int) tx - 12, (int) scaleBottom.getY(), 24, 14, juce::Justification::centredTop);
    }

    g.setFont(juce::FontOptions(Ui::kFontValue, juce::Font::bold));
    g.setColour(Ui::kText);
    juce::String text = (gainDb >= 0.0f ? "+" : "") + juce::String(gainDb, 2) + " dB";
    if (fixed) text += "  [FIJADO]";
    g.drawText(text, valueArea, juce::Justification::centred);
}

// Controles
ControlesComponent::ControlesComponent(AutoLevelAudioProcessor& p) : processor(p)
{
    auto setupLabel = [&](juce::Label& l, const juce::String& t)
    {
        l.setText(t, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centredLeft);
        l.setColour(juce::Label::textColourId, Ui::kTextDim);
        l.setFont(juce::FontOptions(Ui::kFontLabel));
        addAndMakeVisible(l);
    };

    setupLabel(unitLabel, "Unidad");
    setupLabel(speedLabel, "Velocidad");
    setupLabel(fixLabel, "Fijar");
    setupLabel(lookaheadLabel, "Lookahead");

    unitSelector.addItem("LUFS", 1);
    unitSelector.addItem("RMS", 2);
    addAndMakeVisible(unitSelector);

    speedSelector.addItem("Lenta (5 s)", 1);
    speedSelector.addItem("Media (3 s)", 2);
    speedSelector.addItem("Rapida (1 s)", 3);
    addAndMakeVisible(speedSelector);

    addAndMakeVisible(fixButton);
    addAndMakeVisible(lookaheadButton);

    auto& params = processor.getParameters();
    unitAttachment = std::make_unique<ComboAttachment>(params, AutoLevelAudioProcessor::unitParamId, unitSelector);
    speedAttachment = std::make_unique<ComboAttachment>(params, AutoLevelAudioProcessor::speedParamId, speedSelector);
    fixAttachment = std::make_unique<ButtonAttachment>(params, AutoLevelAudioProcessor::fixParamId, fixButton);
    lookaheadAttachment = std::make_unique<ButtonAttachment>(params, AutoLevelAudioProcessor::lookaheadParamId, lookaheadButton);
}

void ControlesComponent::resized()
{
    auto r = getLocalBounds().reduced(10, 6);
    const int gap = Ui::kGap;
    const int labelH = Ui::kLabelHeight;
    const int controlH = juce::jmax(Ui::kMinControlHeight, r.getHeight() - labelH - 4);

    auto place = [&](juce::Rectangle<int> area, juce::Label& label, juce::Component& control)
    {
        label.setBounds(area.removeFromTop(labelH));
        area.removeFromTop(4);
        control.setBounds(area.withHeight(controlH));
    };

    auto unitArea = r.removeFromLeft(juce::jmax(120, r.getWidth() / 5));
    place(unitArea, unitLabel, unitSelector);
    r.removeFromLeft(gap);

    auto speedArea = r.removeFromLeft(juce::jmax(160, r.getWidth() / 4));
    place(speedArea, speedLabel, speedSelector);
    r.removeFromLeft(gap);

    auto fixArea = r.removeFromLeft(juce::jmax(120, r.getWidth() / 4));
    place(fixArea, fixLabel, fixButton);
    r.removeFromLeft(gap);

    place(r, lookaheadLabel, lookaheadButton);
}

// Editor
AutoLevelAudioProcessorEditor::AutoLevelAudioProcessorEditor(AutoLevelAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      header(p),
      inputMeter("ENTRADA", true),
      objetivo(p),
      outputMeter("SALIDA", false),
      ganancia(p),
      controles(p)
{
    setLookAndFeel(&lookAndFeel);
    addAndMakeVisible(header);
    addAndMakeVisible(inputMeter);
    addAndMakeVisible(objetivo);
    addAndMakeVisible(outputMeter);
    addAndMakeVisible(ganancia);
    addAndMakeVisible(controles);

    setResizable(true, true);
    setResizeLimits(820, 520, 1600, 1000);
    setSize(980, 620);
    startTimerHz(15);
}

AutoLevelAudioProcessorEditor::~AutoLevelAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void AutoLevelAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient grad(Ui::kBgTop, 0.0f, 0.0f, Ui::kBgBottom, 0.0f, bounds.getHeight(), false);
    g.setGradientFill(grad);
    g.fillAll();

    g.setColour(juce::Colours::white.withAlpha(0.015f));
    for (float y = 0.0f; y < bounds.getHeight(); y += 4.0f)
        g.drawHorizontalLine((int) y, 0.0f, bounds.getWidth());
}

void AutoLevelAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(Ui::kPadding);

    header.setBounds(area.removeFromTop(Ui::kTopBarHeight));
    area.removeFromTop(Ui::kGap);

    auto bottom = area.removeFromBottom(Ui::kControlsRowHeight);
    controles.setBounds(bottom);
    area.removeFromBottom(Ui::kGap);

    auto gainArea = area.removeFromBottom(Ui::kGainBarHeight);
    ganancia.setBounds(gainArea);
    area.removeFromBottom(Ui::kGap);

    auto main = area;
    const int meterWidth = juce::jmax(180, main.getWidth() / 4);
    inputMeter.setBounds(main.removeFromLeft(meterWidth));
    main.removeFromLeft(Ui::kGap);
    outputMeter.setBounds(main.removeFromRight(meterWidth));
    main.removeFromRight(Ui::kGap);
    objetivo.setBounds(main);
}

void AutoLevelAudioProcessorEditor::timerCallback()
{
    const bool isLufs = ((int) audioProcessor.getParameters().getRawParameterValue(AutoLevelAudioProcessor::unitParamId)->load() == 0);
    const float inLevel = isLufs ? audioProcessor.getInputLufs() : audioProcessor.getInputRms();
    const float outLevel = isLufs ? audioProcessor.getOutputLufs() : audioProcessor.getOutputRms();
    const float inPeak = audioProcessor.getInputPeakDbfs();
    const float outPeak = audioProcessor.getOutputPeakDbfs();

    inputMeter.setValues(inLevel, inPeak, isLufs, inPeak > 0.0f);
    outputMeter.setValues(outLevel, outPeak, isLufs, outPeak > 0.0f);
    objetivo.refresh();

    inputMeter.repaint();
    outputMeter.repaint();
    objetivo.repaint();
    ganancia.repaint();
    controles.repaint();
}
