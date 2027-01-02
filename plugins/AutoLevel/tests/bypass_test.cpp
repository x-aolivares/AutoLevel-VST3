#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "../src/PluginProcessor.h"

static void require(bool cond, const char* msg)
{
    if (! cond)
    {
        std::cerr << "FAIL: " << msg << std::endl;
        std::exit(1);
    }
}

static void fillSine(juce::AudioBuffer<float>& buffer, double sampleRate, double freqHz, float amp, double& phase)
{
    const double phaseInc = juce::MathConstants<double>::twoPi * freqHz / sampleRate;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    for (int i = 0; i < numSamples; ++i)
    {
        const float sample = amp * static_cast<float>(std::sin(phase));
        phase += phaseInc;
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample(ch, i, sample);
    }
}

static float computeRms(const juce::AudioBuffer<float>& buffer)
{
    double sum = 0.0;
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const auto* data = buffer.getReadPointer(ch);
        for (int i = 0; i < numSamples; ++i)
            sum += static_cast<double>(data[i]) * static_cast<double>(data[i]);
    }
    return static_cast<float>(std::sqrt(sum / static_cast<double>(numChannels * numSamples)));
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 512;

    shapes::autolevel::AudioProcessor processor;
    processor.setPlayConfigDetails(2, 2, sampleRate, blockSize);
    processor.prepareToPlay(sampleRate, blockSize);

    auto* targetParam = processor.getParameters().getParameter(shapes::autolevel::AudioProcessor::targetParamId);
    auto* speedParam = processor.getParameters().getParameter(shapes::autolevel::AudioProcessor::speedParamId);
    auto* lookaheadParam = processor.getParameters().getParameter(shapes::autolevel::AudioProcessor::lookaheadParamId);
    auto* bypassParam = processor.getParameters().getParameter(shapes::autolevel::AudioProcessor::bypassParamId);
    require(targetParam != nullptr && speedParam != nullptr && lookaheadParam != nullptr && bypassParam != nullptr,
            "Missing required parameters");

    targetParam->setValueNotifyingHost(targetParam->convertTo0to1(-15.0f));
    speedParam->setValueNotifyingHost(1.0f); // Rapida (1 s)
    lookaheadParam->setValueNotifyingHost(0.0f);
    bypassParam->setValueNotifyingHost(0.0f);

    juce::AudioBuffer<float> buffer(2, blockSize);
    juce::MidiBuffer midi;
    double phase = 0.0;

    // 1. Con bypass OFF, una senal baja (-30 dBFS) debe recibir ganancia positiva.
    const float quietAmp = juce::Decibels::decibelsToGain(-30.0f);
    float lastInputRms = 0.0f;
    float lastOutputRms = 0.0f;
    const int warmupBlocks = static_cast<int>((sampleRate * 5.0) / blockSize);
    for (int b = 0; b < warmupBlocks; ++b)
    {
        fillSine(buffer, sampleRate, 1000.0, quietAmp, phase);
        lastInputRms = computeRms(buffer);
        processor.processBlock(buffer, midi);
        lastOutputRms = computeRms(buffer);
    }

    const float gainBeforeBypassDb = processor.getAppliedGainDb();
    std::cout << "active: gain=" << gainBeforeBypassDb
              << " dB inRms=" << lastInputRms
              << " outRms=" << lastOutputRms << std::endl;
    require(gainBeforeBypassDb > 3.0f, "Expected positive gain with bypass OFF");
    require(lastOutputRms > lastInputRms * 1.4f, "Expected output louder than input with bypass OFF");

    // 2. Con bypass ON (incluso con lookahead ON y senal fuerte), la salida debe ser bit-exacta,
    //    la latencia debe ser 0 y la ganancia guardada no debe variar.
    lookaheadParam->setValueNotifyingHost(1.0f);
    bypassParam->setValueNotifyingHost(1.0f);

    const float loudAmp = juce::Decibels::decibelsToGain(-6.0f);
    float maxAbsDiff = 0.0f;
    const int bypassBlocks = static_cast<int>((sampleRate * 2.0) / blockSize);
    for (int b = 0; b < bypassBlocks; ++b)
    {
        fillSine(buffer, sampleRate, 440.0, loudAmp, phase);
        juce::AudioBuffer<float> expected(buffer);

        processor.processBlock(buffer, midi);

        require(processor.getLatencySamples() == 0, "Expected latency 0 while bypassed");
        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < blockSize; ++i)
            {
                const float diff = std::fabs(buffer.getSample(ch, i) - expected.getSample(ch, i));
                if (diff > maxAbsDiff)
                    maxAbsDiff = diff;
            }
        }
    }

    const float gainAfterBypassDb = processor.getAppliedGainDb();
    std::cout << "bypass: maxAbsDiff=" << maxAbsDiff
              << " gainBefore=" << gainBeforeBypassDb
              << " gainAfter=" << gainAfterBypassDb
              << " latency=" << processor.getLatencySamples() << std::endl;
    require(maxAbsDiff == 0.0f, "Expected bit-exact pass-through while bypassed");
    require(std::fabs(gainAfterBypassDb - gainBeforeBypassDb) < 0.001f,
            "Expected applied gain unchanged while bypassed");

    // 3. Al desactivar bypass, se restaura la latencia de lookahead y el audio vuelve a procesarse.
    bypassParam->setValueNotifyingHost(0.0f);
    fillSine(buffer, sampleRate, 1000.0, quietAmp, phase);
    processor.processBlock(buffer, midi);
    require(processor.getLatencySamples() > 0, "Expected lookahead latency restored after un-bypass");
    require(std::fabs(processor.getAppliedGainDb() - gainBeforeBypassDb) < 0.5f,
            "Expected gain to resume smoothly from preserved value");

    // 4. Round-trip de estado: guardar y restaurar en un procesador nuevo debe
    //    reproducir los parametros (equivalente a reabrir un proyecto de Cubase).
    auto* fixParam = processor.getParameters().getParameter(shapes::autolevel::AudioProcessor::fixParamId);
    auto* unitParam = processor.getParameters().getParameter(shapes::autolevel::AudioProcessor::unitParamId);
    require(fixParam != nullptr && unitParam != nullptr, "Missing fix/unit parameters");
    targetParam->setValueNotifyingHost(targetParam->convertTo0to1(-23.0f));
    speedParam->setValueNotifyingHost(speedParam->convertTo0to1(1.0f));
    lookaheadParam->setValueNotifyingHost(0.0f); // bool: 0.0/1.0 (0.5 no es un valor valido)
    fixParam->setValueNotifyingHost(1.0f);
    unitParam->setValueNotifyingHost(1.0f);

    juce::MemoryBlock savedState;
    processor.getStateInformation(savedState);

    shapes::autolevel::AudioProcessor reopened;
    reopened.setPlayConfigDetails(2, 2, sampleRate, blockSize);
    reopened.prepareToPlay(sampleRate, blockSize);
    reopened.setStateInformation(savedState.getData(), savedState.getSize());

    auto checkParam = [&] (juce::AudioProcessorParameter* a, juce::AudioProcessorParameter* b, const char* msg)
    {
        require(b != nullptr && std::fabs(a->getValue() - b->getValue()) < 0.002f, msg);
    };
    checkParam(targetParam,    reopened.getParameters().getParameter(shapes::autolevel::AudioProcessor::targetParamId),    "State round-trip: target");
    checkParam(speedParam,     reopened.getParameters().getParameter(shapes::autolevel::AudioProcessor::speedParamId),     "State round-trip: speed");
    checkParam(lookaheadParam, reopened.getParameters().getParameter(shapes::autolevel::AudioProcessor::lookaheadParamId), "State round-trip: lookahead");
    checkParam(fixParam,       reopened.getParameters().getParameter(shapes::autolevel::AudioProcessor::fixParamId),       "State round-trip: fix");
    checkParam(unitParam,      reopened.getParameters().getParameter(shapes::autolevel::AudioProcessor::unitParamId),      "State round-trip: unit");
    checkParam(bypassParam,    reopened.getParameters().getParameter(shapes::autolevel::AudioProcessor::bypassParamId),    "State round-trip: bypass");
    std::cout << "state: round-trip OK (target/speed/lookahead/fix/unit/bypass)" << std::endl;

    std::cout << "BYPASS TEST PASSED" << std::endl;
    return 0;
}
