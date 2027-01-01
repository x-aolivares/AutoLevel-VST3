#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <cmath>

// Aplica ganancia lineal uniforme a todos los canales.
// Regla: muestraSalida = muestraEntrada * gananciaLineal.
// Sin asignaciones, sin locks, sin estado por canal.
class GainProcessor
{
public:
    void setGainDb(float newGainDb)
    {
        gainDb.store(newGainDb, std::memory_order_relaxed);
        gainLinear.store(std::pow(10.0f, newGainDb / 20.0f), std::memory_order_relaxed);
    }

    float getGainDb() const
    {
        return gainDb.load(std::memory_order_relaxed);
    }

    float getGainLinear() const
    {
        return gainLinear.load(std::memory_order_relaxed);
    }

    void process(juce::AudioBuffer<float>& buffer) const
    {
        const float gain = gainLinear.load(std::memory_order_relaxed);

        // Camino rápido: 0 dB = identidad bit a bit (no tocar muestras).
        if (gain == 1.0f)
            return;

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            buffer.applyGain(channel, 0, buffer.getNumSamples(), gain);
        }
    }

private:
    std::atomic<float> gainDb { 0.0f };
    std::atomic<float> gainLinear { 1.0f };
};
