#pragma once

#include <cmath>
#include <algorithm>

class GainSmoother
{
public:
    void prepare(double newSampleRate)
    {
        sampleRate = (newSampleRate > 0.0 ? newSampleRate : 44100.0);
        updateCoefficients();
    }

    void reset(float gainLinear)
    {
        current = gainLinear;
        target = gainLinear;
    }

    // Tiempo para SUBIR ganancia (aumentar). Bajar siempre usa fastDecreaseSeconds.
    void setIncreaseTimeSeconds(float seconds)
    {
        increaseTimeSeconds = std::max(0.001f, seconds);
        updateCoefficients();
    }

    void setDecreaseTimeSeconds(float seconds)
    {
        decreaseTimeSeconds = std::max(0.001f, seconds);
        updateCoefficients();
    }

    void setTargetLinear(float gainLinear)
    {
        target = gainLinear;
    }

    inline float getNext()
    {
        const float coeff = (target < current) ? decreaseCoefficient : increaseCoefficient;
        current += (target - current) * coeff;
        return current;
    }

    float getCurrent() const { return current; }
    float getTarget() const { return target; }

private:
    static float coeffForTime(double timeSeconds, double sr)
    {
        const double samples = timeSeconds * sr;
        return static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, samples)));
    }

    void updateCoefficients()
    {
        increaseCoefficient = coeffForTime(increaseTimeSeconds, sampleRate);
        decreaseCoefficient = coeffForTime(decreaseTimeSeconds, sampleRate);
    }

    double sampleRate = 44100.0;
    float increaseTimeSeconds = 5.0f;
    float decreaseTimeSeconds = 1.0f;
    float increaseCoefficient = 0.0001f;
    float decreaseCoefficient = 0.001f;
    float current = 1.0f;
    float target = 1.0f;
};
