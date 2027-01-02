#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>
#include <cmath>

// Medición de nivel sobre una COPIA/lectura de la señal (no modifica el buffer).
// - LUFS short-term (ITU-R BS.1770): K-weighting + ventana deslizante de 3 s.
// - RMS: ventana deslizante de 3 s.
// - Pico de muestra (dBFS) para aviso de clip.
// RT-safe tras prepare(): sin allocations, sin locks, sin disco.
class LevelMeter
{
public:
    void prepare(double newSampleRate, int maxBlockSize, int newNumChannels);
    void reset();

    // Lee la señal para medir. NO modifica el buffer.
    void processBlock(const juce::AudioBuffer<float>& buffer);

    float getLufsShortTerm() const { return lufsShortTerm.load(std::memory_order_relaxed); }
    float getLufsMomentary() const { return lufsMomentary.load(std::memory_order_relaxed); }
    float getRms() const { return rmsLevel.load(std::memory_order_relaxed); }
    float getRmsMomentary() const { return rmsMomentary.load(std::memory_order_relaxed); }
    float getPeakDbfs() const { return peakDbfs.load(std::memory_order_relaxed); }
    bool hasValidMeasurement() const { return windowFull.load(std::memory_order_relaxed); }
    bool hasMomentaryMeasurement() const { return momentaryFull.load(std::memory_order_relaxed); }

private:
    struct BlockEnergy
    {
        double weightedSumSquares = 0.0; // K-weighted
        double unweightedSumSquares = 0.0;
        int sampleCount = 0;
    };

    static constexpr double windowSeconds = 3.0;
    static constexpr double blockSeconds = 0.1; // 100 ms
    static constexpr int numBlocks = static_cast<int>(windowSeconds / blockSeconds); // 30

    void updateCoefficients();
    float computeDbfs(double meanSquare) const;

    double sampleRate = 48000.0;
    int numChannels = 0;
    int samplesPerBlockWindow = 4800;

    // K-weighting por canal: etapa 1 (shelving) + etapa 2 (high-pass)
    std::vector<juce::dsp::IIR::Filter<float>> preFilters;
    std::vector<juce::dsp::IIR::Filter<float>> highPassFilters;
    std::vector<juce::dsp::IIR::Coefficients<float>::Ptr> preCoefficients;
    std::vector<juce::dsp::IIR::Coefficients<float>::Ptr> highPassCoefficients;

    // Acumulación por bloques (ventana deslizante 3 s)
    std::array<BlockEnergy, numBlocks> blocks {};
    int currentBlockIndex = 0;
    int samplesInCurrentBlock = 0;
    BlockEnergy currentAccum {};

    std::atomic<float> lufsShortTerm { -100.0f };
    std::atomic<float> lufsMomentary { -100.0f };
    std::atomic<float> rmsLevel { -100.0f };
    std::atomic<float> rmsMomentary { -100.0f };
    std::atomic<float> peakDbfs { -100.0f };
    std::atomic<bool> windowFull { false };
    std::atomic<bool> momentaryFull { false };
    int filledBlocks = 0;
};
