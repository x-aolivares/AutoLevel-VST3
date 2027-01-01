#include "PluginProcessor.h"
#include "PluginEditor.h"

AutoLevelAudioProcessor::AutoLevelAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMS",
                 {
                     std::make_unique<juce::AudioParameterFloat>(
                         juce::ParameterID { targetParamId, 1 },
                         "Objetivo",
                         juce::NormalisableRange<float>(-40.0f, -6.0f, 0.1f),
                         -15.0f,
                         juce::AudioParameterFloatAttributes().withLabel("dB")),
                     std::make_unique<juce::AudioParameterChoice>(
                         juce::ParameterID { speedParamId, 1 },
                         "Velocidad",
                         juce::StringArray { "Lenta (5 s)", "Media (3 s)", "Rapida (1 s)" },
                         0),
                     std::make_unique<juce::AudioParameterBool>(
                         juce::ParameterID { fixParamId, 1 },
                         "Fijar",
                         false),
                     std::make_unique<juce::AudioParameterChoice>(
                         juce::ParameterID { unitParamId, 1 },
                         "Unidad",
                         juce::StringArray { "LUFS", "RMS" },
                         0)
                 })
{
    targetParameter = parameters.getRawParameterValue(targetParamId);
    speedParameter = parameters.getRawParameterValue(speedParamId);
    fixParameter = parameters.getRawParameterValue(fixParamId);
    unitParameter = parameters.getRawParameterValue(unitParamId);
}

void AutoLevelAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    inputMeter.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    outputMeter.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    gainProcessor.prepare(sampleRate);
    gainProcessor.setSpeedSeconds(getSelectedSpeedSeconds());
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

    return mainOutput.size() <= 8;
}

float AutoLevelAudioProcessor::getSelectedSpeedSeconds() const
{
    const int index = speedParameter != nullptr ? static_cast<int>(speedParameter->load(std::memory_order_relaxed)) : 0;
    switch (index)
    {
        case 1:  return 3.0f; // Media
        case 2:  return 1.0f; // Rápida
        case 0:
        default: return 5.0f; // Lenta
    }
}

bool AutoLevelAudioProcessor::isUsingLufs() const
{
    const int index = unitParameter != nullptr ? static_cast<int>(unitParameter->load(std::memory_order_relaxed)) : 0;
    return index == 0;
}

bool AutoLevelAudioProcessor::isFixEnabled() const
{
    return fixParameter != nullptr && fixParameter->load(std::memory_order_relaxed) > 0.5f;
}

void AutoLevelAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    const int totalInputChannels = getTotalNumInputChannels();
    const int totalOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int channel = totalInputChannels; channel < totalOutputChannels; ++channel)
        buffer.clear(channel, 0, numSamples);

    const float targetDb = targetParameter != nullptr ? targetParameter->load(std::memory_order_relaxed) : -15.0f;
    const bool fixEnabled = isFixEnabled();
    const bool useLufs = isUsingLufs();
    const float speedSeconds = getSelectedSpeedSeconds();

    gainComputer.setTargetDb(targetDb);
    gainComputer.setMaxGainDb(24.0f);
    gainProcessor.setSpeedSeconds(speedSeconds);

    // Medición de entrada sobre lectura (no modifica el buffer).
    inputMeter.processBlock(buffer);

    const float measuredInput = useLufs ? inputMeter.getLufsShortTerm() : inputMeter.getRms();
    const bool signalPresent = measuredInput > -60.0f && measuredInput > -99.0f;

    if (fixEnabled)
    {
        // Congela la ganancia aplicada; sigue midiendo.
        gainProcessor.freeze();
    }
    else
    {
        const float desiredGainDb = gainComputer.computeDb(measuredInput, signalPresent);
        gainProcessor.setTargetDb(desiredGainDb);
    }

    // Única operación sobre el audio: ganancia lineal uniforme (suavizada por muestra).
    gainProcessor.process(buffer);

    // Medición de salida sobre lectura (no modifica el buffer).
    outputMeter.processBlock(buffer);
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

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AutoLevelAudioProcessor();
}
