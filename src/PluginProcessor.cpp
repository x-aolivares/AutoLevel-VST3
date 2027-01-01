#include "PluginProcessor.h"
#include "PluginEditor.h"

AutoLevelAudioProcessor::AutoLevelAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMS",
                 {
                     std::make_unique<juce::AudioParameterFloat>(
                         juce::ParameterID { gainParamId, 1 },
                         "Ganancia",
                         juce::NormalisableRange<float>(-24.0f, 24.0f, 0.01f),
                         0.0f,
                         juce::AudioParameterFloatAttributes().withLabel("dB"))
                 })
{
    gainParameter = parameters.getRawParameterValue(gainParamId);
}

void AutoLevelAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    updateGainFromParameter();
    inputMeter.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    outputMeter.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
}

void AutoLevelAudioProcessor::releaseResources()
{
}

bool AutoLevelAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOutput = layouts.getMainOutputChannelSet();
    const auto& mainInput = layouts.getMainInputChannelSet();

    if (mainOutput.isDisabled())
        return false;

    // Misma configuración de entrada/salida; sin cambios de canales.
    if (mainOutput != mainInput)
        return false;

    // Soporta mono y estéreo (y layouts iguales en general).
    return mainOutput.size() <= 8;
}

void AutoLevelAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    const int totalInputChannels = getTotalNumInputChannels();
    const int totalOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    // Limpia canales de salida extra (si los hubiera) sin tocar la ruta principal.
    for (int channel = totalInputChannels; channel < totalOutputChannels; ++channel)
        buffer.clear(channel, 0, numSamples);

    updateGainFromParameter();

    // Medición de entrada sobre copia/lectura (no modifica el buffer).
    inputMeter.processBlock(buffer);

    // Única operación sobre el audio: ganancia lineal uniforme.
    gainProcessor.process(buffer);

    // Medición de salida sobre lectura (no modifica el buffer).
    outputMeter.processBlock(buffer);
}

void AutoLevelAudioProcessor::updateGainFromParameter()
{
    if (gainParameter == nullptr)
        return;

    // Lectura atómica; sin locks. La conversión dB->lineal ocurre en GainProcessor.
    gainProcessor.setGainDb(gainParameter->load(std::memory_order_relaxed));
}

bool AutoLevelAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* AutoLevelAudioProcessor::createEditor()
{
    return new AutoLevelAudioProcessorEditor(*this);
}

const juce::String AutoLevelAudioProcessor::getName() const
{
    return "AutoLevel";
}

bool AutoLevelAudioProcessor::acceptsMidi() const { return false; }
bool AutoLevelAudioProcessor::producesMidi() const { return false; }
bool AutoLevelAudioProcessor::isMidiEffect() const { return false; }
double AutoLevelAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int AutoLevelAudioProcessor::getNumPrograms() { return 1; }
int AutoLevelAudioProcessor::getCurrentProgram() { return 0; }
void AutoLevelAudioProcessor::setCurrentProgram(int /*index*/) {}
const juce::String AutoLevelAudioProcessor::getProgramName(int /*index*/) { return {}; }
void AutoLevelAudioProcessor::changeProgramName(int /*index*/, const juce::String& /*newName*/) {}

void AutoLevelAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void AutoLevelAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xmlState));
}

// JUCE crea la instancia del plugin con esta función.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AutoLevelAudioProcessor();
}
