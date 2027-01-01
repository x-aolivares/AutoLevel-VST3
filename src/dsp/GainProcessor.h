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
        smoother.reset(currentLinear.load(std::memory_order_relaxed));
    }

    void reset()
    {
        smoother.reset(currentLinear.load(std::memory_order_relaxed));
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

    void setSpeedSeconds(float seconds)
    {
        smoother.setTimeSeconds(seconds);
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

        // Camino rápido: objetivo y actual en 1.0 (0 dB) => identidad bit a bit.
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

            // Guardar último valor del bloque para UI (sin atomic por muestra).
            if (i == numSamples - 1)
                currentLinear.store(gain, std::memory_order_relaxed);
        }

        // Si el bloque fue procesado, asegurar estado actual publicado.
        currentLinear.store(smoother.getCurrent(), std::memory_order_relaxed);
    }

private:
    GainSmoother smoother;
    std::atomic<float> targetDb { 0.0f };
    std::atomic<float> currentLinear { 1.0f };
};
