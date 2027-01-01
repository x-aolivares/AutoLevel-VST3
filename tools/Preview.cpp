#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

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

    AutoLevelAudioProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    if (editor == nullptr)
    {
        std::cerr << "No se pudo crear el editor" << std::endl;
        return 1;
    }

    struct Size { const char* name; int w; int h; };
    const Size sizes[] = {
        { "min", 820, 520 },
        { "normal", 980, 620 },
        { "max", 1600, 1000 }
    };

    for (const auto& s : sizes)
    {
        editor->setBounds(0, 0, s.w, s.h);
        editor->resized();
        editor->repaint();
        saveSnapshot(*editor, outDir.getChildFile(juce::String("ui-") + s.name + ".png"));
    }

    return 0;
}
