#pragma once

// Fase 3: suavizado de ganancia muestra por muestra (sin saltos ni clics).
// Se usará para rampas lineales en dominio lineal o suavizado exponencial.
class GainSmoother
{
public:
    void prepare(double sampleRate);
    void reset(float gainLinear);
    void setTarget(float gainLinear);
    float getNextValue();
    float getCurrentValue() const;

private:
    double sampleRate = 44100.0;
    float current = 1.0f;
    float target = 1.0f;
    float step = 0.0f;
    int rampSamplesRemaining = 0;
};
