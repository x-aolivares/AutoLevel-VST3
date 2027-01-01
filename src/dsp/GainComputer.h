#pragma once

// Fase 3: cálculo de ganancia objetivo.
// gananciaDb = objetivo - nivelMedido, limitada a +/-maxGainDb.
// Si el nivel medido indica silencio/por debajo de -60, mantiene la última ganancia.
class GainComputer
{
public:
    void setTargetDb(float newTargetDb);
    void setMaxGainDb(float newMaxGainDb);

    float computeGainDb(float measuredLevelDb, bool signalPresent) const;
    float getLastGainDb() const;

private:
    float targetDb = -15.0f;
    float maxGainDb = 24.0f;
    float lastGainDb = 0.0f;
};
