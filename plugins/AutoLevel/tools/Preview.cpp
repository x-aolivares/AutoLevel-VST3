#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include <cmath>
#include <iostream>
#include <memory>

#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"

static void saveSnapshot(juce::Component& component, juce::File file)
{
    auto image = component.createComponentSnapshot(component.getLocalBounds(), true, 1.0f);
    if (! image.isValid())
    {
        std::cerr << "Snapshot invalido: " << file.getFullPathName() << std::endl;
        return;
    }

    file.getParentDirectory().createDirectory();
    juce::PNGImageFormat png;
    std::unique_ptr<juce::FileOutputStream> out(file.createOutputStream());
    if (out == nullptr)
    {
        std::cerr << "No se pudo escribir: " << file.getFullPathName() << std::endl;
        return;
    }

    png.writeImageToStream(image, *out);
    std::cout << "Guardado: " << file.getFullPathName() << std::endl;
}

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    juce::File outDir = juce::File::getCurrentWorkingDirectory().getChildFile("preview");
    if (argc > 1)
        outDir = juce::File(argv[1]);

    shapes::autolevel::AudioProcessor processor;
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 512;
    processor.setPlayConfigDetails(2, 2, sampleRate, blockSize);
    processor.prepareToPlay(sampleRate, blockSize);

    std::unique_ptr<shapes::autolevel::AudioProcessorEditor> editor(
        dynamic_cast<shapes::autolevel::AudioProcessorEditor*>(processor.createEditor()));
    if (editor == nullptr)
    {
        std::cerr << "No se pudo crear el editor" << std::endl;
        return 1;
    }

    editor->setBounds(0, 0, 1120, 630);
    editor->resized();

    // Pasar audio real (tono modulado en volumen) para validar vúmetro y curva del analizador.
    auto* targetParam = processor.getParameters().getParameter(shapes::autolevel::AudioProcessor::targetParamId);
    auto* speedParam  = processor.getParameters().getParameter(shapes::autolevel::AudioProcessor::speedParamId);
    if (targetParam != nullptr) targetParam->setValueNotifyingHost(targetParam->convertTo0to1(-15.0f));
    if (speedParam != nullptr)  speedParam->setValueNotifyingHost(1.0f); // Rapida (1 s)

    juce::AudioBuffer<float> buffer(2, blockSize);
    juce::MidiBuffer midi;
    double phase = 0.0;
    const double phaseInc = juce::MathConstants<double>::twoPi * 440.0 / sampleRate;
    const int blocksPerTick = static_cast<int>(sampleRate / (20.0 * blockSize)); // ~20 Hz

    for (int tick = 0; tick < 160; ++tick)
    {
        const float modDb = -20.0f + 5.5f * std::sin((float) tick * 0.14f);
        const float amp = juce::Decibels::decibelsToGain(modDb);
        for (int b = 0; b < blocksPerTick; ++b)
        {
            for (int i = 0; i < blockSize; ++i)
            {
                const float s = amp * static_cast<float>(std::sin(phase));
                phase += phaseInc;
                buffer.setSample(0, i, s);
                buffer.setSample(1, i, s);
            }
            processor.processBlock(buffer, midi);
        }
        editor->stepMetersAndRefresh();
    }

    juce::MessageManager::getInstance()->runDispatchLoopUntil(50);
    editor->repaint();
    saveSnapshot(*editor, outDir.getChildFile("ui-normal.png"));

    // Capturas de extremos de OBJETIVO.
    if (targetParam != nullptr)
    {
        for (float db : { -40.0f, -23.0f, -6.0f })
        {
            targetParam->setValueNotifyingHost(targetParam->convertTo0to1(db));
            juce::MessageManager::getInstance()->runDispatchLoopUntil(40);
            editor->repaint();
            saveSnapshot(*editor, outDir.getChildFile("ui-objetivo-" + juce::String((int) db) + ".png"));
        }
    }

    return 0;
}
