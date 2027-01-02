#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <cmath>
#include "Smoothing.h"

// Aplica ganancia lineal uniforme a todos los canales, con suavizado por muestra.
// Regla: muestraSalida = muestraEntrada * gananciaLineal.
class GainProcessor
{
public:
    void prepare(double sampleRate)
    {
        smoother.prepare(sampleRate);
        smoother.setDecreaseTimeSeconds(1.0f); // bajar ganancia rápido (seguridad ante audio fuerte)
        smoother.reset(currentLinear.load(std::memory_order_relaxed));
    }

    void reset()
    {
        smoother.reset(currentLinear.load(std::memory_order_relaxed));
    }

    void restoreGainDb(float db)
    {
        const float linear = std::pow(10.0f, db / 20.0f);
        currentLinear.store(linear, std::memory_order_relaxed);
        targetDb.store(db, std::memory_order_relaxed);
        smoother.reset(linear);
        smoother.setTargetLinear(linear);
    }

    void setTargetDb(float db)
    {
        targetDb.store(db, std::memory_order_relaxed);
        smoother.setTargetLinear(std::pow(10.0f, db / 20.0f));
    }

    void freeze()
    {
        const float current = smoother.getCurrent();
        smoother.setTargetLinear(current);
        targetDb.store(juce::Decibels::gainToDecibels(current, -100.0f), std::memory_order_relaxed);
    }

    // Velocidad elegida = tiempo para SUBIR ganancia.
    void setSpeedSeconds(float seconds)
    {
        smoother.setIncreaseTimeSeconds(seconds);
    }

    float getTargetDb() const { return targetDb.load(std::memory_order_relaxed); }
    float getCurrentLinear() const { return currentLinear.load(std::memory_order_relaxed); }
    float getCurrentDb() const { return juce::Decibels::gainToDecibels(currentLinear.load(std::memory_order_relaxed), -100.0f); }

    void process(juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();

        if (numChannels <= 0 || numSamples <= 0)
            return;

        const float targetLinear = smoother.getTarget();
        const float current = smoother.getCurrent();
        if (current == 1.0f && targetLinear == 1.0f)
        {
            currentLinear.store(1.0f, std::memory_order_relaxed);
            return;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            const float gain = smoother.getNext();

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.getWritePointer(ch)[i] *= gain;
        }

        currentLinear.store(smoother.getCurrent(), std::memory_order_relaxed);
    }

private:
    GainSmoother smoother;
    std::atomic<float> targetDb { 0.0f };
    std::atomic<float> currentLinear { 1.0f };
};
