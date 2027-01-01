#pragma once

#include <cmath>
#include <algorithm>

class GainSmoother
{
public:
    void prepare(double newSampleRate)
    {
        sampleRate = (newSampleRate > 0.0 ? newSampleRate : 44100.0);
        updateCoefficient();
    }

    void reset(float gainLinear)
    {
        current = gainLinear;
        target = gainLinear;
    }

    void setTimeSeconds(float seconds)
    {
        timeSeconds = std::max(0.001f, seconds);
        updateCoefficient();
    }

    void setTargetLinear(float gainLinear)
    {
        target = gainLinear;
    }

    // Avanza una muestra. Llamar por muestra en el hilo de audio.
    inline float getNext()
    {
        current += (target - current) * coefficient;
        return current;
    }

    float getCurrent() const { return current; }
    float getTarget() const { return target; }

private:
    void updateCoefficient()
    {
        // Coeficiente exponencial por muestra para aproximarse suavemente.
        const double samples = timeSeconds * sampleRate;
        coefficient = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, samples)));
    }

    double sampleRate = 44100.0;
    float timeSeconds = 5.0f;
    float coefficient = 0.0001f;
    float current = 1.0f;
    float target = 1.0f;
};
