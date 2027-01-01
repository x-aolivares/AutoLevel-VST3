#include "LevelMeter.h"

#include <algorithm>

namespace
{
constexpr float minusInfinityDb = -100.0f;
constexpr float silenceThreshold = 1.0e-12f;
}

void LevelMeter::prepare(double newSampleRate, int /*maxBlockSize*/, int newNumChannels)
{
    sampleRate = (newSampleRate > 0.0 ? newSampleRate : 48000.0);
    numChannels = std::max(0, newNumChannels);
    samplesPerBlockWindow = std::max(1, static_cast<int>(sampleRate * blockSeconds));

    updateCoefficients();
    reset();
}

void LevelMeter::updateCoefficients()
{
    preFilters.clear();
    highPassFilters.clear();

    preFilters.resize(static_cast<size_t>(numChannels));
    highPassFilters.resize(static_cast<size_t>(numChannels));

    // ITU-R BS.1770 K-weighting parameters
    constexpr double highShelfFc = 1681.974450955533;
    constexpr double highShelfGainDb = 3.999843853973347;
    constexpr double highShelfQ = 0.7071752369554196;
    constexpr double highPassFc = 38.13547087602444;
    constexpr double highPassQ = 0.5003270373238773;

    auto preCoeff = juce::dsp::IIR::Coefficients<float>::makeHighShelf(
        sampleRate, highShelfFc, highShelfQ, std::pow(10.0, highShelfGainDb / 20.0));
    auto hpCoeff = juce::dsp::IIR::Coefficients<float>::makeHighPass(
        sampleRate, highPassFc, highPassQ);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        preFilters[static_cast<size_t>(ch)].coefficients = preCoeff;
        highPassFilters[static_cast<size_t>(ch)].coefficients = hpCoeff;
        preFilters[static_cast<size_t>(ch)].reset();
        highPassFilters[static_cast<size_t>(ch)].reset();
    }
}

void LevelMeter::reset()
{
    for (auto& block : blocks)
        block = {};

    currentBlockIndex = 0;
    samplesInCurrentBlock = 0;
    filledBlocks = 0;
    currentAccum = {};

    for (auto& filter : preFilters)
        filter.reset();
    for (auto& filter : highPassFilters)
        filter.reset();

    lufsShortTerm.store(minusInfinityDb, std::memory_order_relaxed);
    lufsMomentary.store(minusInfinityDb, std::memory_order_relaxed);
    rmsLevel.store(minusInfinityDb, std::memory_order_relaxed);
    rmsMomentary.store(minusInfinityDb, std::memory_order_relaxed);
    peakDbfs.store(minusInfinityDb, std::memory_order_relaxed);
    windowFull.store(false, std::memory_order_relaxed);
    momentaryFull.store(false, std::memory_order_relaxed);
}

void LevelMeter::processBlock(const juce::AudioBuffer<float>& buffer)
{
    const int bufferChannels = buffer.getNumChannels();
    const int bufferSamples = buffer.getNumSamples();
    const int channelsToRead = std::min(bufferChannels, numChannels);

    if (channelsToRead <= 0 || bufferSamples <= 0)
        return;

    // Pico de muestra (lectura, no modifica buffer)
    float blockPeak = 0.0f;
    for (int ch = 0; ch < channelsToRead; ++ch)
    {
        const auto* data = buffer.getReadPointer(ch);
        for (int i = 0; i < bufferSamples; ++i)
        {
            const float absValue = std::abs(data[i]);
            if (absValue > blockPeak)
                blockPeak = absValue;
        }
    }

    const float blockPeakDb = (blockPeak > 0.0f)
        ? juce::Decibels::gainToDecibels(blockPeak, minusInfinityDb)
        : minusInfinityDb;

    // Mantener el pico más alto reciente (decay simple por bloque para que baje)
    const float previousPeak = peakDbfs.load(std::memory_order_relaxed);
    const float decayedPeak = previousPeak - 0.5f; // decaimiento suave por bloque
    peakDbfs.store(std::max(blockPeakDb, decayedPeak), std::memory_order_relaxed);

    // Medición por muestra (K-weighted y RMS) sobre copia/lectura
    for (int i = 0; i < bufferSamples; ++i)
    {
        double weightedSumSquaresThisSample = 0.0;
        double unweightedSumSquaresThisSample = 0.0;

        for (int ch = 0; ch < channelsToRead; ++ch)
        {
            const float input = buffer.getReadPointer(ch)[i];
            const float weighted = highPassFilters[static_cast<size_t>(ch)].processSample(
                preFilters[static_cast<size_t>(ch)].processSample(input));

            // Peso de canal: 1.0 para L/R/C/LFE (simplificado), 1.41 para surrounds no implementado.
            // Para estéreo/mono (caso principal) el peso es 1.0.
            constexpr double channelWeight = 1.0;
            weightedSumSquaresThisSample += channelWeight * static_cast<double>(weighted) * static_cast<double>(weighted);
            unweightedSumSquaresThisSample += static_cast<double>(input) * static_cast<double>(input);
        }

        currentAccum.weightedSumSquares += weightedSumSquaresThisSample;
        currentAccum.unweightedSumSquares += unweightedSumSquaresThisSample;
        currentAccum.sampleCount += 1;
        samplesInCurrentBlock += 1;

        if (samplesInCurrentBlock >= samplesPerBlockWindow)
        {
            blocks[static_cast<size_t>(currentBlockIndex)] = currentAccum;
            currentBlockIndex = (currentBlockIndex + 1) % numBlocks;
            currentAccum = {};
            samplesInCurrentBlock = 0;

            if (filledBlocks < numBlocks)
            {
                ++filledBlocks;
                if (filledBlocks >= numBlocks)
                    windowFull.store(true, std::memory_order_relaxed);
            }

            // Calcular niveles sobre la ventana completa (3 s)
            double totalWeighted = 0.0;
            double totalUnweighted = 0.0;
            int totalSamples = 0;
            for (const auto& block : blocks)
            {
                totalWeighted += block.weightedSumSquares;
                totalUnweighted += block.unweightedSumSquares;
                totalSamples += block.sampleCount;
            }

            if (totalSamples > 0)
            {
                const double meanWeighted = totalWeighted / static_cast<double>(totalSamples);
                const double meanUnweighted = totalUnweighted / (static_cast<double>(totalSamples) * static_cast<double>(channelsToRead));

                // LUFS short-term: -0.691 + 10*log10(meanSquareWeighted)
                if (meanWeighted > silenceThreshold)
                    lufsShortTerm.store(static_cast<float>(-0.691 + 10.0 * std::log10(meanWeighted)), std::memory_order_relaxed);
                else
                    lufsShortTerm.store(minusInfinityDb, std::memory_order_relaxed);

                // RMS en dBFS
                if (meanUnweighted > silenceThreshold)
                    rmsLevel.store(static_cast<float>(10.0 * std::log10(meanUnweighted)), std::memory_order_relaxed);
                else
                    rmsLevel.store(minusInfinityDb, std::memory_order_relaxed);
            }

            // Ventana momentary (400 ms = últimos 4 bloques)
            const int momentaryBlocksCount = 4;
            if (filledBlocks >= momentaryBlocksCount)
            {
                double mWeighted = 0.0;
                double mUnweighted = 0.0;
                int mSamples = 0;
                for (int b = 0; b < momentaryBlocksCount; ++b)
                {
                    const int index = (currentBlockIndex - 1 - b + numBlocks) % numBlocks;
                    const auto& block = blocks[static_cast<size_t>(index)];
                    mWeighted += block.weightedSumSquares;
                    mUnweighted += block.unweightedSumSquares;
                    mSamples += block.sampleCount;
                }

                if (mSamples > 0)
                {
                    const double meanWeighted = mWeighted / static_cast<double>(mSamples);
                    const double meanUnweighted = mUnweighted / (static_cast<double>(mSamples) * static_cast<double>(channelsToRead));

                    if (meanWeighted > silenceThreshold)
                        lufsMomentary.store(static_cast<float>(-0.691 + 10.0 * std::log10(meanWeighted)), std::memory_order_relaxed);
                    else
                        lufsMomentary.store(minusInfinityDb, std::memory_order_relaxed);

                    if (meanUnweighted > silenceThreshold)
                        rmsMomentary.store(static_cast<float>(10.0 * std::log10(meanUnweighted)), std::memory_order_relaxed);
                    else
                        rmsMomentary.store(minusInfinityDb, std::memory_order_relaxed);

                    momentaryFull.store(true, std::memory_order_relaxed);
                }
            }
        }
    }
}
