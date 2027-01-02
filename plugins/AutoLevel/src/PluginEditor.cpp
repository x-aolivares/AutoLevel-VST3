#include "PluginEditor.h"
#include "BinaryData.h"

#include <cmath>

namespace
{
float valueToAngle(float value, float minVal, float maxVal, float startAngle, float endAngle)
{
    const float t = juce::jlimit(0.0f, 1.0f, (value - minVal) / (maxVal - minVal));
    return startAngle + t * (endAngle - startAngle);
}

// Punto sobre un círculo usando la convención de rotación JUCE (0 = arriba, horario +).
juce::Point<float> polarPoint(juce::Point<float> centre, float radius, float angleRad)
{
    return {
        centre.x + std::sin(angleRad) * radius,
        centre.y - std::cos(angleRad) * radius
    };
}

float dbToAnalyzerY(float db, juce::Rectangle<float> area)
{
    const float clamped = juce::jlimit(-44.0f, 2.0f, db);
    return juce::jmap(clamped, -44.0f, 2.0f, area.getBottom(), area.getY());
}
}

shapes::ui::LookAndFeel::LookAndFeel()
{
    knobBaseImage = juce::ImageCache::getFromMemory(BinaryData::knob_base_png,
                                                    BinaryData::knob_base_pngSize);
    setColour(juce::Label::textColourId, shapes::ui::kInk);
}

void shapes::ui::LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float>((float) x, (float) y, (float) width, (float) height);
    const auto centre = bounds.getCentre();
    const float drawSize = juce::jmin(bounds.getWidth(), bounds.getHeight());
    const float visualRadius = drawSize * 0.5f * shapes::ui::kKnobAssetFillRatio;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // 1. Sombra fija proyectada hacia abajo-derecha (luz superior izquierda).
    const float shadowRadius = visualRadius * 1.18f;
    const auto shadowCentre = centre.translated(visualRadius * 0.08f, visualRadius * 0.12f);
    juce::ColourGradient shadow(juce::Colours::black.withAlpha(0.42f),
                                shadowCentre.x, shadowCentre.y,
                                juce::Colours::black.withAlpha(0.0f),
                                shadowCentre.x + shadowRadius, shadowCentre.y,
                                true);
    shadow.addColour(0.68, juce::Colours::black.withAlpha(0.32f));
    shadow.addColour(0.86, juce::Colours::black.withAlpha(0.10f));
    g.setGradientFill(shadow);
    g.fillEllipse(shadowCentre.x - shadowRadius, shadowCentre.y - shadowRadius,
                  shadowRadius * 2.0f, shadowRadius * 2.0f);

    // 2. Perilla frontal fotorrealista (sin raya) rotada alrededor de su centro exacto.
    if (knobBaseImage.isValid())
    {
        const float imgW = (float) knobBaseImage.getWidth();
        const float imgH = (float) knobBaseImage.getHeight();
        const float sx = drawSize / imgW;
        const float sy = drawSize / imgH;

        auto xform = juce::AffineTransform::translation(-imgW * 0.5f, -imgH * 0.5f)
                         .scaled(sx, sy)
                         .rotated(angle)
                         .translated(centre.x, centre.y);

        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImageTransformed(knobBaseImage, xform, false);
    }
    else
    {
        g.setColour(juce::Colour(0xff181818u));
        g.fillEllipse(centre.x - visualRadius, centre.y - visualRadius,
                      visualRadius * 2.0f, visualRadius * 2.0f);
    }

    // 3. Raya blanca pintada por código sobre la baquelita.
    const float lineInner = visualRadius * 0.18f;
    const float lineOuter = visualRadius * 0.72f;
    const float lineLength = lineOuter - lineInner;
    const float lineWidth = juce::jmax(1.8f, visualRadius * 0.068f);

    auto lineXform = juce::AffineTransform::rotation(angle).translated(centre.x, centre.y);

    juce::Path groove;
    groove.addRoundedRectangle(-lineWidth * 0.62f, -lineOuter - lineWidth * 0.12f,
                               lineWidth * 1.24f, lineLength + lineWidth * 0.24f,
                               lineWidth * 0.62f);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillPath(groove, lineXform);

    juce::Path pointer;
    pointer.addRoundedRectangle(-lineWidth * 0.5f, -lineOuter, lineWidth, lineLength, lineWidth * 0.5f);
    g.setColour(shapes::ui::kPointer);
    g.fillPath(pointer, lineXform);
}

// RackButton (LED redondo superior + botón biselado tipo hardware vintage)
shapes::ui::RackButton::RackButton(const juce::String& labelText) : juce::Button(labelText) {}

void shapes::ui::RackButton::setLit(bool shouldBeLit)
{
    if (lit != shouldBeLit)
    {
        lit = shouldBeLit;
        repaint();
    }
}

void shapes::ui::RackButton::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    const auto bounds = getLocalBounds().toFloat();
    const float h = bounds.getHeight();
    const float ledAreaH = h * 0.40f;
    const auto ledCentre = juce::Point<float>(bounds.getCentreX(), bounds.getY() + ledAreaH * 0.46f);
    const float ledRadius = juce::jmin(bounds.getWidth(), h) * 0.085f;

    // Halo cálido ámbar sobre la placa crema cuando está encendido.
    if (lit)
    {
        const float haloR = ledRadius * 3.1f;
        juce::ColourGradient halo(shapes::ui::kAmberGlow.withAlpha(0.55f), ledCentre.x, ledCentre.y,
                                  shapes::ui::kAmberGlow.withAlpha(0.0f), ledCentre.x + haloR, ledCentre.y, true);
        g.setGradientFill(halo);
        g.fillEllipse(ledCentre.x - haloR, ledCentre.y - haloR, haloR * 2.0f, haloR * 2.0f);
    }

    // Bisel del LED.
    g.setColour(juce::Colour(0xff23201bu));
    g.fillEllipse(ledCentre.x - ledRadius * 1.3f, ledCentre.y - ledRadius * 1.3f,
                  ledRadius * 2.6f, ledRadius * 2.6f);

    if (lit)
    {
        juce::ColourGradient bulb(juce::Colour(0xfffff2c6u), ledCentre.x - ledRadius * 0.25f, ledCentre.y - ledRadius * 0.25f,
                                  juce::Colour(0xffd97b1au), ledCentre.x + ledRadius, ledCentre.y + ledRadius, true);
        g.setGradientFill(bulb);
    }
    else
    {
        juce::ColourGradient bulb(juce::Colour(0xff6b5e4bu), ledCentre.x - ledRadius * 0.25f, ledCentre.y - ledRadius * 0.25f,
                                  juce::Colour(0xff28231du), ledCentre.x + ledRadius, ledCentre.y + ledRadius, true);
        g.setGradientFill(bulb);
    }
    g.fillEllipse(ledCentre.x - ledRadius, ledCentre.y - ledRadius, ledRadius * 2.0f, ledRadius * 2.0f);

    // Botón físico rectangular biselado.
    auto btnRect = bounds.withTrimmedTop(ledAreaH).reduced(2.0f, 1.0f);
    if (down)
        btnRect.translate(0.0f, 1.2f);

    const float corner = juce::jmax(3.0f, btnRect.getHeight() * 0.14f);

    // Sombra bajo el botón.
    g.setColour(juce::Colours::black.withAlpha(0.32f));
    g.fillRoundedRectangle(btnRect.translated(1.0f, 2.5f), corner);

    // Glow exterior sutil cuando está iluminado.
    if (lit)
    {
        g.setColour(shapes::ui::kAmberGlow.withAlpha(0.28f));
        g.fillRoundedRectangle(btnRect.expanded(2.5f), corner + 2.0f);
    }

    // Cuerpo del botón.
    if (lit)
    {
        juce::ColourGradient fill(juce::Colour(0xffffe2a0u), btnRect.getCentreX(), btnRect.getY(),
                                  juce::Colour(0xffd98a32u), btnRect.getCentreX(), btnRect.getBottom(), false);
        g.setGradientFill(fill);
    }
    else
    {
        const auto topCol = highlighted ? juce::Colour(0xff4c4842u) : juce::Colour(0xff3e3a35u);
        const auto botCol = highlighted ? juce::Colour(0xff272421u) : juce::Colour(0xff1e1c19u);
        juce::ColourGradient fill(topCol, btnRect.getCentreX(), btnRect.getY(),
                                  botCol, btnRect.getCentreX(), btnRect.getBottom(), false);
        g.setGradientFill(fill);
    }
    g.fillRoundedRectangle(btnRect, corner);

    // Bisel y borde.
    g.setColour(lit ? juce::Colour(0xff6b3e12u) : juce::Colour(0xff12110fu));
    g.drawRoundedRectangle(btnRect.reduced(0.5f), corner, 1.2f);

    g.setColour(juce::Colours::white.withAlpha(lit ? 0.45f : 0.16f));
    g.drawHorizontalLine((int) (btnRect.getY() + 1.5f), btnRect.getX() + corner, btnRect.getRight() - corner);

    // Etiqueta condensada nítida.
    g.setColour(lit ? juce::Colour(0xff1d1409u) : juce::Colour(0xfff0ebe0u));
    g.setFont(juce::FontOptions(btnRect.getHeight() * 0.46f, juce::Font::bold));
    g.drawText(getButtonText(), btnRect, juce::Justification::centred, false);
}

// Editor
shapes::autolevel::AudioProcessorEditor::AudioProcessorEditor(shapes::autolevel::AudioProcessor& p)
    : juce::AudioProcessorEditor(&p),
      audioProcessor(p)
{
    setLookAndFeel(&lookAndFeel);

    faceplateImage = juce::ImageCache::getFromMemory(BinaryData::faceplate_png,
                                                     BinaryData::faceplate_pngSize);

    outputHistoryDb.fill(-44.0f);
    inputHistoryDb.fill(-44.0f);

    // 1. OBJETIVO (continua: -40 a -6 dB, default -15.0 dB).
    targetSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    targetSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    targetSlider.setRotaryParameters(shapes::ui::kTargetStartAngle, shapes::ui::kTargetEndAngle, true);
    targetSlider.setDoubleClickReturnValue(true, AutoGainConstants::kDefaultTargetDb);
    targetSlider.onValueChange = [this] { repaint(); };
    addAndMakeVisible(targetSlider);

    // 2. LOOKAHEAD (2 posiciones fijas: OFF / 3 s).
    lookaheadSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    lookaheadSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    lookaheadSlider.setRotaryParameters(shapes::ui::kLookaheadStartAngle, shapes::ui::kLookaheadEndAngle, true);
    lookaheadSlider.setRange(0.0, 1.0, 1.0);
    lookaheadSlider.setDoubleClickReturnValue(true, 0.0);
    lookaheadSlider.onValueChange = [this] { repaint(); };
    addAndMakeVisible(lookaheadSlider);

    // 3. VELOCIDAD (3 posiciones fijas: 5 s / 3 s / 1 s).
    speedSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    speedSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    speedSlider.setRotaryParameters(shapes::ui::kSpeedStartAngle, shapes::ui::kSpeedEndAngle, true);
    speedSlider.setRange(0.0, 2.0, 1.0);
    speedSlider.setDoubleClickReturnValue(true, 0.0);
    speedSlider.onValueChange = [this] { repaint(); };
    addAndMakeVisible(speedSlider);

    // 4. Botones CONTROL: FIJAR, LUFS, RMS.
    fixButton.setClickingTogglesState(true);
    fixButton.onClick = [this] { fixButton.setLit(fixButton.getToggleState()); repaint(); };
    addAndMakeVisible(fixButton);

    auto& params = audioProcessor.getParameters();
    lufsButton.onClick = [this]
    {
        if (auto* pUnit = audioProcessor.getParameters().getParameter(shapes::autolevel::AudioProcessor::unitParamId))
            pUnit->setValueNotifyingHost(0.0f);
    };
    rmsButton.onClick = [this]
    {
        if (auto* pUnit = audioProcessor.getParameters().getParameter(shapes::autolevel::AudioProcessor::unitParamId))
            pUnit->setValueNotifyingHost(1.0f);
    };
    addAndMakeVisible(lufsButton);
    addAndMakeVisible(rmsButton);

    targetAttachment    = std::make_unique<SliderAttachment>(params, shapes::autolevel::AudioProcessor::targetParamId, targetSlider);
    lookaheadAttachment = std::make_unique<SliderAttachment>(params, shapes::autolevel::AudioProcessor::lookaheadParamId, lookaheadSlider);
    speedAttachment     = std::make_unique<SliderAttachment>(params, shapes::autolevel::AudioProcessor::speedParamId, speedSlider);
    fixAttachment       = std::make_unique<ButtonAttachment>(params, shapes::autolevel::AudioProcessor::fixParamId, fixButton);

    if (auto* pUnit = params.getParameter(shapes::autolevel::AudioProcessor::unitParamId))
    {
        unitAttachment = std::make_unique<juce::ParameterAttachment>(
            *pUnit,
            [this](float newValue)
            {
                const bool isLufs = (newValue < 0.5f);
                lufsButton.setLit(isLufs);
                rmsButton.setLit(!isLufs);
                repaint();
            });
        unitAttachment->sendInitialUpdate();
    }

    fixButton.setLit(fixButton.getToggleState());
    displayedGainDb = audioProcessor.getAppliedGainDb();

    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio((double) shapes::ui::kDesignWidth / (double) shapes::ui::kDesignHeight);

    setResizable(true, true);
    setResizeLimits(800, 450, 1600, 900);
    setSize(1120, 630);
    startTimerHz(20);
}

shapes::autolevel::AudioProcessorEditor::~AudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void shapes::autolevel::AudioProcessorEditor::stepMetersAndRefresh()
{
    // Sincronizar LED de FIJAR (útil cuando cambia por automatización del host).
    fixButton.setLit(audioProcessor.isFixEnabled());

    const bool isLufs = ((int) audioProcessor.getParameters().getRawParameterValue(shapes::autolevel::AudioProcessor::unitParamId)->load() == 0);
    lufsButton.setLit(isLufs);
    rmsButton.setLit(!isLufs);

    // Balística suave del vúmetro de ganancia.
    const float rawGainDb = juce::jlimit(-AutoGainConstants::kMaxGainDb,
                                         AutoGainConstants::kMaxGainDb,
                                         audioProcessor.getAppliedGainDb());
    displayedGainDb += (rawGainDb - displayedGainDb) * 0.28f;

    // Guardar lectura en el historial del analizador.
    const float outDb = isLufs ? audioProcessor.getOutputLufs() : audioProcessor.getOutputRms();
    const float inDb  = isLufs ? audioProcessor.getInputLufs()  : audioProcessor.getInputRms();
    outputHistoryDb[(size_t) historyWriteIndex] = juce::jlimit(-44.0f, 2.0f, outDb);
    inputHistoryDb[(size_t) historyWriteIndex]  = juce::jlimit(-44.0f, 2.0f, inDb);
    historyWriteIndex = (historyWriteIndex + 1) % kHistorySize;
    if (historyWriteIndex == 0)
        historyFilled = true;

    repaint();
}

void shapes::autolevel::AudioProcessorEditor::timerCallback()
{
    stepMetersAndRefresh();
}

void shapes::autolevel::AudioProcessorEditor::drawVersionText(juce::Graphics& g, float scale) const
{
    g.setColour(shapes::ui::kInk);
    g.setFont(juce::FontOptions(17.5f * scale, juce::Font::bold));
    g.drawText("v" AUTOLEVEL_VERSION,
               juce::Rectangle<float>(1092.0f * scale, 88.0f * scale, 88.0f * scale, 26.0f * scale),
               juce::Justification::centred, false);
}

void shapes::autolevel::AudioProcessorEditor::drawTargetScale(juce::Graphics& g, float scale) const
{
    const juce::Point<float> centre { shapes::ui::kTargetKnobCx * scale, shapes::ui::kTargetKnobCy * scale };
    const float minDb = AutoGainConstants::kMinTargetDb;
    const float maxDb = AutoGainConstants::kMaxTargetDb;

    const float rTickInner = 86.0f * scale;
    const float rMinorOuter = 94.0f * scale;
    const float rMajorOuter = 102.0f * scale;
    const float rLabel = 121.0f * scale;

    for (int db = (int) minDb; db <= (int) maxDb; ++db)
    {
        const bool isMajor = (db == -40 || db == -35 || db == -30 || db == -25
                              || db == -20 || db == -15 || db == -10 || db == -6);
        const bool isCentreMark = (db == -23);

        const float angle = valueToAngle((float) db, minDb, maxDb,
                                         shapes::ui::kTargetStartAngle, shapes::ui::kTargetEndAngle);
        const auto p0 = polarPoint(centre, rTickInner, angle);
        const float outer = isMajor ? rMajorOuter : (isCentreMark ? (rMinorOuter + 4.0f * scale) : rMinorOuter);
        const auto p1 = polarPoint(centre, outer, angle);

        g.setColour(isMajor ? shapes::ui::kInk : shapes::ui::kInk.withAlpha(isCentreMark ? 0.85f : 0.45f));
        g.drawLine(p0.x, p0.y, p1.x, p1.y, (isMajor ? 2.1f : 1.1f) * scale);
    }

    const int majorValues[] = { -40, -35, -30, -25, -20, -15, -10, -6 };
    g.setFont(juce::FontOptions(18.0f * scale, juce::Font::bold));
    g.setColour(shapes::ui::kInk);

    for (int db : majorValues)
    {
        const float angle = valueToAngle((float) db, minDb, maxDb,
                                         shapes::ui::kTargetStartAngle, shapes::ui::kTargetEndAngle);
        const auto pt = polarPoint(centre, rLabel, angle);
        const float boxW = 46.0f * scale;
        const float boxH = 22.0f * scale;
        g.drawText(juce::String(db),
                   juce::Rectangle<float>(pt.x - boxW * 0.5f, pt.y - boxH * 0.5f, boxW, boxH),
                   juce::Justification::centred, false);
    }

    g.setFont(juce::FontOptions(20.0f * scale, juce::Font::bold));
    g.drawText("OBJETIVO",
               juce::Rectangle<float>((shapes::ui::kTargetKnobCx - 90.0f) * scale,
                                      382.0f * scale,
                                      180.0f * scale,
                                      26.0f * scale),
               juce::Justification::centred, false);

    g.setFont(juce::FontOptions(14.5f * scale, juce::Font::bold));
    g.setColour(shapes::ui::kInkDim);
    g.drawText(juce::String((float) targetSlider.getValue(), 1) + " dB",
               juce::Rectangle<float>((shapes::ui::kTargetKnobCx - 60.0f) * scale,
                                      407.0f * scale,
                                      120.0f * scale,
                                      20.0f * scale),
               juce::Justification::centred, false);
}

void shapes::autolevel::AudioProcessorEditor::drawLookaheadScale(juce::Graphics& g, float scale) const
{
    const juce::Point<float> centre { shapes::ui::kLookaheadKnobCx * scale, shapes::ui::kLookaheadKnobCy * scale };
    const float rTickInner = 51.0f * scale;
    const float rTickOuter = 61.0f * scale;
    const float rLabel = 77.0f * scale;

    struct Opt { float angle; const char* text; };
    const Opt opts[] = {
        { shapes::ui::kLookaheadStartAngle, "OFF" },
        { shapes::ui::kLookaheadEndAngle,   "3 s" }
    };

    g.setFont(juce::FontOptions(15.5f * scale, juce::Font::bold));
    g.setColour(shapes::ui::kInk);

    for (const auto& opt : opts)
    {
        const auto p0 = polarPoint(centre, rTickInner, opt.angle);
        const auto p1 = polarPoint(centre, rTickOuter, opt.angle);
        g.drawLine(p0.x, p0.y, p1.x, p1.y, 2.0f * scale);

        const auto pt = polarPoint(centre, rLabel, opt.angle);
        g.drawText(opt.text,
                   juce::Rectangle<float>(pt.x - 24.0f * scale, pt.y - 10.0f * scale,
                                          48.0f * scale, 20.0f * scale),
                   juce::Justification::centred, false);
    }

    g.setFont(juce::FontOptions(17.5f * scale, juce::Font::bold));
    g.drawText("LOOKAHEAD",
               juce::Rectangle<float>((shapes::ui::kLookaheadKnobCx - 70.0f) * scale,
                                      300.0f * scale,
                                      140.0f * scale,
                                      22.0f * scale),
               juce::Justification::centred, false);
}

void shapes::autolevel::AudioProcessorEditor::drawSpeedScale(juce::Graphics& g, float scale) const
{
    const juce::Point<float> centre { shapes::ui::kSpeedKnobCx * scale, shapes::ui::kSpeedKnobCy * scale };
    const float rTickInner = 51.0f * scale;
    const float rTickOuter = 61.0f * scale;
    const float rLabel = 76.0f * scale;

    struct Opt { float angle; const char* text; };
    const Opt opts[] = {
        { shapes::ui::kSpeedStartAngle, "5 s" },
        { 0.0f,                 "3 s" },
        { shapes::ui::kSpeedEndAngle,   "1 s" }
    };

    g.setFont(juce::FontOptions(15.5f * scale, juce::Font::bold));
    g.setColour(shapes::ui::kInk);

    for (const auto& opt : opts)
    {
        const auto p0 = polarPoint(centre, rTickInner, opt.angle);
        const auto p1 = polarPoint(centre, rTickOuter, opt.angle);
        g.drawLine(p0.x, p0.y, p1.x, p1.y, 2.0f * scale);

        const auto pt = polarPoint(centre, rLabel, opt.angle);
        g.drawText(opt.text,
                   juce::Rectangle<float>(pt.x - 22.0f * scale, pt.y - 10.0f * scale,
                                          44.0f * scale, 20.0f * scale),
                   juce::Justification::centred, false);
    }

    g.setFont(juce::FontOptions(17.5f * scale, juce::Font::bold));
    g.drawText("VELOCIDAD",
               juce::Rectangle<float>((shapes::ui::kSpeedKnobCx - 70.0f) * scale,
                                      300.0f * scale,
                                      140.0f * scale,
                                      22.0f * scale),
               juce::Justification::centred, false);
}

void shapes::autolevel::AudioProcessorEditor::drawControlBracket(juce::Graphics& g, float scale) const
{
    const float leftX = 468.0f * scale;
    const float rightX = 728.0f * scale;
    const float topY = 344.0f * scale;
    const float dropY = 353.0f * scale;
    const float midX = (leftX + rightX) * 0.5f;
    const float gapHalf = 48.0f * scale;

    g.setColour(shapes::ui::kInk);
    g.drawLine(leftX, dropY, leftX, topY, 1.5f * scale);
    g.drawLine(leftX, topY, midX - gapHalf, topY, 1.5f * scale);
    g.drawLine(midX + gapHalf, topY, rightX, topY, 1.5f * scale);
    g.drawLine(rightX, topY, rightX, dropY, 1.5f * scale);

    g.setFont(juce::FontOptions(15.0f * scale, juce::Font::bold));
    g.drawText("CONTROL",
               juce::Rectangle<float>(midX - gapHalf, topY - 10.0f * scale, gapHalf * 2.0f, 20.0f * scale),
               juce::Justification::centred, false);
}

void shapes::autolevel::AudioProcessorEditor::drawVuMeter(juce::Graphics& g, float scale) const
{
    const auto dial = juce::Rectangle<float>(shapes::ui::kVuDialX * scale, shapes::ui::kVuDialY * scale,
                                             shapes::ui::kVuDialW * scale, shapes::ui::kVuDialH * scale);
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(dial.toNearestInt());

        const auto pivot = juce::Point<float>(dial.getCentreX(), dial.getBottom() + 42.0f * scale);
        const float rArcOuter = 122.0f * scale;
        const float rArcInner = 115.0f * scale;
        const float rTickOuter = 128.0f * scale;
        const float rLabel = 143.0f * scale;

        const float minDb = -AutoGainConstants::kMaxGainDb; // -24
        const float maxDb =  AutoGainConstants::kMaxGainDb; // +24
        const float startA = -0.80f; // -45.8°
        const float endA   =  0.80f; // +45.8°

        // Arco base (-24 a +12 dB en negro, +12 a +24 dB en rojo).
        const float splitA = valueToAngle(12.0f, minDb, maxDb, startA, endA);

        juce::Path blackArc;
        blackArc.addCentredArc(pivot.x, pivot.y, rArcOuter, rArcOuter, 0.0f, startA, splitA, true);
        g.setColour(shapes::ui::kInk);
        g.strokePath(blackArc, juce::PathStrokeType(1.7f * scale));

        juce::Path innerArc;
        innerArc.addCentredArc(pivot.x, pivot.y, rArcInner, rArcInner, 0.0f, startA, splitA, true);
        g.strokePath(innerArc, juce::PathStrokeType(1.0f * scale));

        juce::Path redArc;
        redArc.addCentredArc(pivot.x, pivot.y, (rArcOuter + rArcInner) * 0.5f, (rArcOuter + rArcInner) * 0.5f,
                             0.0f, splitA, endA, true);
        g.setColour(shapes::ui::kVuRed);
        g.strokePath(redArc, juce::PathStrokeType(5.0f * scale));

        // Marcas cada 2 dB y etiquetas cada 6 dB (-24..+24).
        g.setFont(juce::FontOptions(13.0f * scale, juce::Font::bold));
        for (int db = -24; db <= 24; db += 2)
        {
            const bool isMajor = (db % 6 == 0);
            const float a = valueToAngle((float) db, minDb, maxDb, startA, endA);
            const auto p0 = polarPoint(pivot, rArcInner, a);
            const auto p1 = polarPoint(pivot, isMajor ? rTickOuter : rArcOuter, a);
            g.setColour(db > 12 ? shapes::ui::kVuRed : shapes::ui::kInk);
            g.drawLine(p0.x, p0.y, p1.x, p1.y, (isMajor ? 1.8f : 1.0f) * scale);

            if (isMajor)
            {
                const auto pt = polarPoint(pivot, rLabel, a);
                const juce::String text = (db > 0 ? "+" : "") + juce::String(db);
                g.drawText(text,
                           juce::Rectangle<float>(pt.x - 18.0f * scale, pt.y - 8.0f * scale,
                                                  36.0f * scale, 16.0f * scale),
                           juce::Justification::centred, false);
            }
        }

        // Unidad en el centro del dial.
        g.setColour(shapes::ui::kInk);
        g.setFont(juce::FontOptions(20.0f * scale, juce::Font::bold));
        g.drawText("dB",
                   juce::Rectangle<float>(dial.getCentreX() - 28.0f * scale,
                                          dial.getBottom() - 48.0f * scale,
                                          56.0f * scale, 24.0f * scale),
                   juce::Justification::centred, false);

        // Aguja en vivo con sombra proyectada sobre el fondo iluminado.
        const float needleAngle = valueToAngle(displayedGainDb, minDb, maxDb, startA, endA);
        const float needleLen = 132.0f * scale;
        const auto tip = polarPoint(pivot, needleLen, needleAngle);

        // Sombra suave.
        g.setColour(juce::Colours::black.withAlpha(0.28f));
        g.drawLine(pivot.x + 2.5f * scale, pivot.y + 3.0f * scale,
                   tip.x + 2.5f * scale, tip.y + 3.0f * scale, 3.0f * scale);

        // Aguja principal afilada.
        juce::Path needle;
        const auto perp = juce::Point<float>(std::cos(needleAngle), std::sin(needleAngle));
        needle.startNewSubPath(pivot + perp * (1.8f * scale));
        needle.lineTo(tip + perp * (0.55f * scale));
        needle.lineTo(tip - perp * (0.55f * scale));
        needle.lineTo(pivot - perp * (1.8f * scale));
        needle.closeSubPath();
        g.setColour(shapes::ui::kInk);
        g.fillPath(needle);

        // Viñeta interior sutil del cristal.
        g.setColour(juce::Colours::black.withAlpha(0.18f));
        g.drawRect(dial, 2.0f * scale);
    }

    // Etiqueta serigrafiada debajo del bisel del vúmetro.
    g.setColour(shapes::ui::kInk);
    g.setFont(juce::FontOptions(19.0f * scale, juce::Font::bold));
    g.drawText("GANANCIA",
               juce::Rectangle<float>(shapes::ui::kVuDialX * scale, 408.0f * scale,
                                      shapes::ui::kVuDialW * scale, 24.0f * scale),
               juce::Justification::centred, false);
}

void shapes::autolevel::AudioProcessorEditor::drawAnalyzer(juce::Graphics& g, float scale) const
{
    const auto glass = juce::Rectangle<float>(shapes::ui::kAnalyzerX * scale, shapes::ui::kAnalyzerY * scale,
                                              shapes::ui::kAnalyzerW * scale, shapes::ui::kAnalyzerH * scale);
    const auto plot = glass.reduced(44.0f * scale, 20.0f * scale).withTrimmedLeft(8.0f * scale);

    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(glass.toNearestInt());

        // Cuadrícula horizontal cálida y escala real en dB.
        const int gridDbs[] = { -40, -30, -20, -15, -6, 0 };
        g.setFont(juce::FontOptions(12.5f * scale, juce::Font::plain));
        for (int db : gridDbs)
        {
            const float y = dbToAnalyzerY((float) db, plot);
            g.setColour(shapes::ui::kGridLine.withAlpha(db == -15 ? 0.45f : 0.30f));
            g.drawHorizontalLine((int) y, plot.getX(), plot.getRight());

            g.setColour(shapes::ui::kCreamTrace.withAlpha(0.65f));
            const juce::String lbl = (db == 0) ? "0 dB" : juce::String(db);
            g.drawText(lbl,
                       juce::Rectangle<float>(glass.getX() + 6.0f * scale, y - 8.0f * scale,
                                              42.0f * scale, 16.0f * scale),
                       juce::Justification::centredRight, false);
        }

        // Guías verticales sutiles.
        for (int i = 0; i <= 10; ++i)
        {
            const float x = plot.getX() + (plot.getWidth() * (float) i) / 10.0f;
            g.setColour(shapes::ui::kGridLine.withAlpha(0.20f));
            g.drawVerticalLine((int) x, plot.getY(), plot.getBottom());
        }

        // Línea punteada del OBJETIVO real.
        const bool isLufs = ((int) audioProcessor.getParameters().getRawParameterValue(shapes::autolevel::AudioProcessor::unitParamId)->load() == 0);
        const float targetDb = (float) targetSlider.getValue();
        const float targetY = dbToAnalyzerY(targetDb, plot);

        juce::Path targetLine;
        targetLine.startNewSubPath(plot.getX(), targetY);
        targetLine.lineTo(plot.getRight(), targetY);
        juce::Path dashed;
        const float dashes[] = { 6.0f * scale, 5.0f * scale };
        juce::PathStrokeType(1.4f * scale).createDashedStroke(dashed, targetLine, dashes, 2);
        g.setColour(shapes::ui::kCreamTrace.withAlpha(0.78f));
        g.fillPath(dashed);

        g.setFont(juce::FontOptions(12.5f * scale, juce::Font::bold));
        g.drawText(juce::String(targetDb, 1) + (isLufs ? " LUFS" : " dBFS"),
                   juce::Rectangle<float>(plot.getX() + 6.0f * scale, targetY - 19.0f * scale,
                                          96.0f * scale, 17.0f * scale),
                   juce::Justification::centredLeft, false);

        // Curvas reales de historial (entrada en crema fina, salida en ámbar fósforo con relleno).
        const int count = historyFilled ? kHistorySize : historyWriteIndex;
        if (count >= 2)
        {
            const int startIdx = historyFilled ? historyWriteIndex : 0;
            juce::Path inPath, outPath, fillPath;

            for (int i = 0; i < count; ++i)
            {
                const int idx = (startIdx + i) % kHistorySize;
                const float x = plot.getX() + (plot.getWidth() * (float) i) / (float) (kHistorySize - 1);
                const float yIn  = dbToAnalyzerY(inputHistoryDb[(size_t) idx], plot);
                const float yOut = dbToAnalyzerY(outputHistoryDb[(size_t) idx], plot);

                if (i == 0)
                {
                    inPath.startNewSubPath(x, yIn);
                    outPath.startNewSubPath(x, yOut);
                    fillPath.startNewSubPath(x, plot.getBottom());
                    fillPath.lineTo(x, yOut);
                }
                else
                {
                    inPath.lineTo(x, yIn);
                    outPath.lineTo(x, yOut);
                    fillPath.lineTo(x, yOut);
                }

                if (i == count - 1)
                    fillPath.lineTo(x, plot.getBottom());
            }
            fillPath.closeSubPath();

            // Relleno cálido traslúcido bajo la curva de salida.
            juce::ColourGradient areaFill(shapes::ui::kAmberTrace.withAlpha(0.28f), plot.getCentreX(), plot.getY(),
                                          shapes::ui::kAmberTrace.withAlpha(0.02f), plot.getCentreX(), plot.getBottom(), false);
            g.setGradientFill(areaFill);
            g.fillPath(fillPath);

            // Trazo de entrada (crema fino).
            g.setColour(shapes::ui::kCreamTrace.withAlpha(0.55f));
            g.strokePath(inPath, juce::PathStrokeType(1.4f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // Halo + trazo principal de salida (fósforo ámbar).
            g.setColour(shapes::ui::kAmberTrace.withAlpha(0.26f));
            g.strokePath(outPath, juce::PathStrokeType(5.0f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(shapes::ui::kAmberTrace);
            g.strokePath(outPath, juce::PathStrokeType(2.2f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Lectura superior derecha (coherente con vúmetro y unidad activa).
        const float outLevel = isLufs ? audioProcessor.getOutputLufs() : audioProcessor.getOutputRms();
        const float gainDb = audioProcessor.getAppliedGainDb();
        const juce::String outText = (outLevel <= -99.0f)
            ? juce::String("-inf")
            : juce::String(outLevel, 1) + (isLufs ? " LUFS" : " dBFS");
        const juce::String gainText = (gainDb >= 0.0f ? "+" : "") + juce::String(gainDb, 1) + " dB";
        juce::String readout = outText + "  |  " + gainText;
        if (audioProcessor.isFixEnabled())
            readout += "  [FIJADO]";

        g.setColour(shapes::ui::kCreamTrace.withAlpha(0.92f));
        g.setFont(juce::FontOptions(15.5f * scale, juce::Font::bold));
        g.drawText(readout,
                   juce::Rectangle<float>(plot.getRight() - 280.0f * scale, glass.getY() + 6.0f * scale,
                                          274.0f * scale, 22.0f * scale),
                   juce::Justification::centredRight, false);

        // Brillo diagonal muy sutil de cristal ahumado.
        juce::Path sheen;
        sheen.startNewSubPath(glass.getX() + glass.getWidth() * 0.14f, glass.getY());
        sheen.lineTo(glass.getX() + glass.getWidth() * 0.30f, glass.getY());
        sheen.lineTo(glass.getX() + glass.getWidth() * 0.12f, glass.getBottom());
        sheen.lineTo(glass.getX() + glass.getWidth() * 0.02f, glass.getBottom());
        sheen.closeSubPath();
        juce::ColourGradient sheenGrad(juce::Colours::white.withAlpha(0.06f), glass.getX(), glass.getY(),
                                       juce::Colours::white.withAlpha(0.0f), glass.getX(), glass.getBottom(), false);
        g.setGradientFill(sheenGrad);
        g.fillPath(sheen);
    }
}

void shapes::autolevel::AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff141414u));

    if (faceplateImage.isValid())
    {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(faceplateImage, getLocalBounds().toFloat(),
                    juce::RectanglePlacement::stretchToFit);
    }

    const float scale = (float) getWidth() / shapes::ui::kDesignWidth;
    drawVersionText(g, scale);
    drawTargetScale(g, scale);
    drawLookaheadScale(g, scale);
    drawSpeedScale(g, scale);
    drawControlBracket(g, scale);
    drawVuMeter(g, scale);
    drawAnalyzer(g, scale);
}

void shapes::autolevel::AudioProcessorEditor::paintOverChildren(juce::Graphics&) {}

void shapes::autolevel::AudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / shapes::ui::kDesignWidth;

    auto placeKnob = [&](juce::Slider& s, float cx, float cy, float visualRadius)
    {
        const float drawSize = (visualRadius * 2.0f / shapes::ui::kKnobAssetFillRatio) * scale;
        s.setBounds(juce::Rectangle<float>(cx * scale - drawSize * 0.5f,
                                           cy * scale - drawSize * 0.5f,
                                           drawSize,
                                           drawSize).toNearestInt());
    };

    placeKnob(targetSlider,    shapes::ui::kTargetKnobCx,    shapes::ui::kTargetKnobCy,    shapes::ui::kTargetKnobRadius);
    placeKnob(lookaheadSlider, shapes::ui::kLookaheadKnobCx, shapes::ui::kLookaheadKnobCy, shapes::ui::kSmallKnobRadius);
    placeKnob(speedSlider,     shapes::ui::kSpeedKnobCx,     shapes::ui::kSpeedKnobCy,     shapes::ui::kSmallKnobRadius);

    const float btnW = 78.0f * scale;
    const float btnH = 60.0f * scale;
    const float btnY = 352.0f * scale;
    fixButton.setBounds (juce::Rectangle<float>(468.0f * scale, btnY, btnW, btnH).toNearestInt());
    lufsButton.setBounds(juce::Rectangle<float>(559.0f * scale, btnY, btnW, btnH).toNearestInt());
    rmsButton.setBounds (juce::Rectangle<float>(650.0f * scale, btnY, btnW, btnH).toNearestInt());
}
