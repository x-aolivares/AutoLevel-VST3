#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

shapes::autolevel::AudioProcessor::AudioProcessor()
    : juce::AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMS",
                 {
                     std::make_unique<juce::AudioParameterFloat>(
                         juce::ParameterID { targetParamId, 1 },
                         "Objetivo",
                         juce::NormalisableRange<float>(AutoGainConstants::kMinTargetDb, AutoGainConstants::kMaxTargetDb, 0.1f),
                         AutoGainConstants::kDefaultTargetDb,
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
                         0),
                     std::make_unique<juce::AudioParameterBool>(
                         juce::ParameterID { lookaheadParamId, 1 },
                         "Lookahead 3 s",
                         false),
                     std::make_unique<juce::AudioParameterBool>(
                         juce::ParameterID { bypassParamId, 1 },
                         "Bypass",
                         false)
                 })
{
    targetParameter = parameters.getRawParameterValue(targetParamId);
    speedParameter = parameters.getRawParameterValue(speedParamId);
    fixParameter = parameters.getRawParameterValue(fixParamId);
    unitParameter = parameters.getRawParameterValue(unitParamId);
    lookaheadParameter = parameters.getRawParameterValue(lookaheadParamId);
    bypassParameter = parameters.getRawParameterValue(bypassParamId);

    AutoGainControllerConfig config;
    config.maxGainDb = AutoGainConstants::kMaxGainDb;
    config.silenceGateDb = AutoGainConstants::kSilenceGateDb;
    config.bigChangeThresholdLu = AutoGainConstants::kBigChangeThresholdLu;
    config.bigChangeSustainSeconds = AutoGainConstants::kBigChangeSustainSeconds;
    config.overshootSafetyLu = AutoGainConstants::kOvershootSafetyLu;
    autoGainController.setConfig(config);
}

void shapes::autolevel::AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

    inputMeter.prepare(currentSampleRate, samplesPerBlock, getTotalNumOutputChannels());
    outputMeter.prepare(currentSampleRate, samplesPerBlock, getTotalNumOutputChannels());
    gainProcessor.prepare(currentSampleRate);
    gainProcessor.setSpeedSeconds(getSelectedSpeedSeconds());

    const float restoredGainDb = savedGainDb.load(std::memory_order_relaxed);
    gainProcessor.restoreGainDb(restoredGainDb);
    autoGainController.reset(restoredGainDb);

    // Lookahead buffer (solo audio). Asignación aquí (no en audio thread).
    const int maxDelay = static_cast<int>(std::ceil(currentSampleRate * AutoGainConstants::kShortTermWindowSeconds));
    delayBuffers.assign(static_cast<size_t>(juce::jmax(1, getTotalNumOutputChannels())),
                        std::vector<float>(static_cast<size_t>(maxDelay), 0.0f));
    delayWritePosition = 0;
    delayLengthSamples = maxDelay;

    updateLookaheadLatency();
}

void shapes::autolevel::AudioProcessor::releaseResources()
{
}

bool shapes::autolevel::AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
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

float shapes::autolevel::AudioProcessor::getSelectedSpeedSeconds() const
{
    const int index = speedParameter != nullptr ? static_cast<int>(speedParameter->load(std::memory_order_relaxed)) : 0;
    switch (index)
    {
        case 1:  return AutoGainConstants::kIncreaseMediumSeconds;
        case 2:  return AutoGainConstants::kIncreaseFastSeconds;
        case 0:
        default: return AutoGainConstants::kIncreaseSlowSeconds;
    }
}

bool shapes::autolevel::AudioProcessor::isUsingLufs() const
{
    const int index = unitParameter != nullptr ? static_cast<int>(unitParameter->load(std::memory_order_relaxed)) : 0;
    return index == 0;
}

bool shapes::autolevel::AudioProcessor::isFixEnabled() const
{
    return fixParameter != nullptr && fixParameter->load(std::memory_order_relaxed) > 0.5f;
}

bool shapes::autolevel::AudioProcessor::isLookaheadEnabled() const
{
    return lookaheadParameter != nullptr && lookaheadParameter->load(std::memory_order_relaxed) > 0.5f;
}

bool shapes::autolevel::AudioProcessor::isBypassed() const
{
    return bypassParameter != nullptr && bypassParameter->load(std::memory_order_relaxed) > 0.5f;
}

void shapes::autolevel::AudioProcessor::updateLookaheadLatency()
{
    const int latency = (!isBypassed() && isLookaheadEnabled()) ? delayLengthSamples : 0;
    setLatencySamples(latency);
}

static bool bufferHasSignal(const juce::AudioBuffer<float>& buffer, float thresholdDbfs)
{
    const float threshold = juce::Decibels::decibelsToGain(thresholdDbfs);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        const auto* data = buffer.getReadPointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            if (std::abs(data[i]) > threshold)
                return true;
        }
    }
    return false;
}

void shapes::autolevel::AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    const int totalInputChannels = getTotalNumInputChannels();
    const int totalOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int channel = totalInputChannels; channel < totalOutputChannels; ++channel)
        buffer.clear(channel, 0, numSamples);

    const float targetDb = targetParameter != nullptr ? targetParameter->load(std::memory_order_relaxed) : AutoGainConstants::kDefaultTargetDb;
    const bool fixEnabled = isFixEnabled();
    const bool useLufs = isUsingLufs();
    const bool lookaheadEnabled = isLookaheadEnabled();
    const float speedSeconds = getSelectedSpeedSeconds();
    const bool bypassed = isBypassed();

    updateLookaheadLatency();

    if (bypassed)
    {
        // True bypass: no modifica audio, no contamina medición ni altera ganancia/latencia.
        outputMeter.processBlock(buffer);
        return;
    }

    gainProcessor.setSpeedSeconds(speedSeconds);

    // Medición sobre señal sin retraso (lectura). No copiar/asignar en audio thread.
    const bool blockSignal = bufferHasSignal(buffer, AutoGainConstants::kSilenceGateDb);

    bool transportRunning = true;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
            transportRunning = pos->getIsPlaying();
    }

    // Medir solo cuando no hay gate por silencio/transporte (no contaminar medición).
    const bool canMeasure = transportRunning && blockSignal;
    if (canMeasure)
        inputMeter.processBlock(buffer);

    const float shortTerm = useLufs ? inputMeter.getLufsShortTerm() : inputMeter.getRms();
    const float momentary = useLufs ? inputMeter.getLufsMomentary() : inputMeter.getRmsMomentary();
    const bool hasShortTerm = inputMeter.hasValidMeasurement();
    const bool hasMomentary = inputMeter.hasMomentaryMeasurement();

    AutoGainInput in;
    in.targetDb = targetDb;
    in.shortTermDb = shortTerm;
    in.momentaryDb = momentary;
    in.hasShortTerm = hasShortTerm;
    in.hasMomentary = hasMomentary;
    in.transportRunning = transportRunning;
    in.blockSignalPresent = blockSignal;
    in.fixEnabled = fixEnabled;
    in.currentGainDb = gainProcessor.getCurrentDb();
    in.dtSeconds = (currentSampleRate > 0.0 ? static_cast<float>(numSamples / currentSampleRate) : 0.0f);

    const auto out = autoGainController.process(in);

    // Fijar tiene prioridad sobre todo.
    if (fixEnabled)
        gainProcessor.freeze();
    else
        gainProcessor.setTargetDb(out.desiredGainDb);

    // Lookahead: retrasar solo el audio (no la medición).
    if (lookaheadEnabled && delayLengthSamples > 0 && !delayBuffers.empty())
    {
        for (int ch = 0; ch < juce::jmin(totalInputChannels, (int) delayBuffers.size()); ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            auto& delay = delayBuffers[static_cast<size_t>(ch)];
            int writePos = delayWritePosition;

            for (int i = 0; i < numSamples; ++i)
            {
                const float input = data[i];
                const float delayed = delay[static_cast<size_t>(writePos)];
                delay[static_cast<size_t>(writePos)] = input;
                data[i] = delayed;
                writePos++;
                if (writePos >= delayLengthSamples)
                    writePos = 0;
            }

            if (ch == 0)
                delayWritePosition = writePos;
        }
        // Si hay más canales de los que tenemos en delay, limpiar (caso raro).
        for (int ch = (int) delayBuffers.size(); ch < totalOutputChannels; ++ch)
            buffer.clear(ch, 0, numSamples);
    }

    // Única operación sobre el audio: ganancia lineal uniforme (suavizada por muestra).
    gainProcessor.process(buffer);

    // Medición de salida sobre lectura (no modifica el buffer).
    outputMeter.processBlock(buffer);

    savedGainDb.store(gainProcessor.getCurrentDb(), std::memory_order_relaxed);
}

bool shapes::autolevel::AudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* shapes::autolevel::AudioProcessor::createEditor()
{
    return new shapes::autolevel::AudioProcessorEditor(*this);
}

const juce::String shapes::autolevel::AudioProcessor::getName() const
{
    return "AutoLevel";
}

bool shapes::autolevel::AudioProcessor::acceptsMidi() const { return false; }
bool shapes::autolevel::AudioProcessor::producesMidi() const { return false; }
bool shapes::autolevel::AudioProcessor::isMidiEffect() const { return false; }
double shapes::autolevel::AudioProcessor::getTailLengthSeconds() const { return 0.0; }

int shapes::autolevel::AudioProcessor::getNumPrograms() { return 1; }
int shapes::autolevel::AudioProcessor::getCurrentProgram() { return 0; }
void shapes::autolevel::AudioProcessor::setCurrentProgram(int /*index*/) {}
const juce::String shapes::autolevel::AudioProcessor::getProgramName(int /*index*/) { return {}; }
void shapes::autolevel::AudioProcessor::changeProgramName(int /*index*/, const juce::String& /*newName*/) {}

void shapes::autolevel::AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    state.setProperty("savedGainDb", gainProcessor.getCurrentDb(), nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void shapes::autolevel::AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState == nullptr)
        return;

    if (xmlState->hasTagName(parameters.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xmlState);
        parameters.replaceState(tree);

        const float restored = static_cast<float>((double) tree.getProperty("savedGainDb", 0.0));
        savedGainDb.store(restored, std::memory_order_relaxed);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new shapes::autolevel::AudioProcessor();
}
