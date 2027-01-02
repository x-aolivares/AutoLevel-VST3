#pragma once

#include <algorithm>
#include <cmath>
#include "AutoGainConstants.h"

struct AutoGainControllerConfig
{
    float maxGainDb = AutoGainConstants::kMaxGainDb;
    float silenceGateDb = AutoGainConstants::kSilenceGateDb;
    float bigChangeThresholdLu = AutoGainConstants::kBigChangeThresholdLu;
    float bigChangeSustainSeconds = AutoGainConstants::kBigChangeSustainSeconds;
    float overshootSafetyLu = AutoGainConstants::kOvershootSafetyLu;
};

struct AutoGainInput
{
    float targetDb = AutoGainConstants::kDefaultTargetDb;
    float shortTermDb = -100.0f;
    float momentaryDb = -100.0f;
    bool hasShortTerm = false;
    bool hasMomentary = false;
    bool transportRunning = true;
    bool blockSignalPresent = false;
    bool fixEnabled = false;
    float currentGainDb = 0.0f;
    float dtSeconds = 0.0f;
};

struct AutoGainOutput
{
    float desiredGainDb = 0.0f;
    bool gateHold = false;
    bool useFastCorrection = false;
    float referenceInputDb = -100.0f;
};

class AutoGainController
{
public:
    void setConfig(const AutoGainControllerConfig& newConfig) { config = newConfig; }
    const AutoGainControllerConfig& getConfig() const { return config; }

    void reset(float gainDb = 0.0f)
    {
        lastGainDb = std::clamp(gainDb, -config.maxGainDb, config.maxGainDb);
        referenceInputDb = -100.0f;
        hasReference = false;
        bigChangeAccumSeconds = 0.0f;
    }

    void setLastGainDb(float gainDb)
    {
        lastGainDb = std::clamp(gainDb, -config.maxGainDb, config.maxGainDb);
    }

    float getLastGainDb() const { return lastGainDb; }
    float getReferenceInputDb() const { return referenceInputDb; }
    bool hasReferenceLevel() const { return hasReference; }

    AutoGainOutput process(const AutoGainInput& input)
    {
        AutoGainOutput out;
        out.desiredGainDb = lastGainDb;
        out.referenceInputDb = referenceInputDb;

        const float gateLevel = input.hasMomentary ? input.momentaryDb
                                 : (input.hasShortTerm ? input.shortTermDb : -100.0f);
        const bool belowGate = (gateLevel <= config.silenceGateDb) || gateLevel <= -99.0f;

        // Gate: silencio/transporte detenido. Congela ganancia y no contaminar medición.
        if (!input.transportRunning || !input.blockSignalPresent || belowGate)
        {
            out.gateHold = true;
            out.desiredGainDb = lastGainDb;
            return out;
        }

        // Fijar tiene prioridad sobre todo: la ganancia no cambia.
        if (input.fixEnabled)
        {
            out.desiredGainDb = lastGainDb;
            return out;
        }

        // Sin medición válida: no hay base para decidir.
        if (!input.hasMomentary && !input.hasShortTerm)
        {
            out.desiredGainDb = lastGainDb;
            return out;
        }

        const float decisionLevel = input.hasMomentary ? input.momentaryDb : input.shortTermDb;
        const float predictedOutputDb = decisionLevel + input.currentGainDb;

        // Excepción: salida prevista supera objetivo por más del margen => bajar de inmediato.
        if (predictedOutputDb > input.targetDb + config.overshootSafetyLu)
        {
            const float fastLevel = input.hasMomentary ? input.momentaryDb : decisionLevel;
            lastGainDb = clampGain(input.targetDb - fastLevel);
            referenceInputDb = fastLevel;
            hasReference = true;
            bigChangeAccumSeconds = 0.0f;
            out.desiredGainDb = lastGainDb;
            out.useFastCorrection = true;
            out.referenceInputDb = referenceInputDb;
            return out;
        }

        // Cambio grande: diferencia > umbral sostenida >= 1 s.
        if (hasReference)
        {
            const float deltaLu = std::abs(decisionLevel - referenceInputDb);
            if (deltaLu > config.bigChangeThresholdLu)
                bigChangeAccumSeconds += std::max(0.0f, input.dtSeconds);
            else
                bigChangeAccumSeconds = 0.0f;
        }
        else
        {
            bigChangeAccumSeconds = 0.0f;
        }

        const bool bigChange = hasReference && bigChangeAccumSeconds >= config.bigChangeSustainSeconds;

        if (bigChange)
        {
            const float fastLevel = input.hasMomentary ? input.momentaryDb : decisionLevel;
            lastGainDb = clampGain(input.targetDb - fastLevel);
            referenceInputDb = fastLevel;
            hasReference = true;
            bigChangeAccumSeconds = 0.0f;
            out.desiredGainDb = lastGainDb;
            out.useFastCorrection = true;
            out.referenceInputDb = referenceInputDb;
            return out;
        }

        // Cambio pequeño/normal: usar short-term y la velocidad elegida.
        if (input.hasShortTerm)
        {
            lastGainDb = clampGain(input.targetDb - input.shortTermDb);

            // Si hay cambio grande pendiente (no sostenido aún), no actualizar referencia
            // para poder medir el sostenido.
            const float deltaLu = hasReference ? std::abs(input.shortTermDb - referenceInputDb) : 0.0f;
            const bool pendingBigChange = hasReference && deltaLu > config.bigChangeThresholdLu;
            if (!pendingBigChange)
            {
                referenceInputDb = input.shortTermDb;
                hasReference = true;
                bigChangeAccumSeconds = 0.0f;
            }

            out.desiredGainDb = lastGainDb;
            out.referenceInputDb = referenceInputDb;
            return out;
        }

        // Solo momentary disponible (sin 3 s todavía): permitir atenuar, no subir.
        if (input.hasMomentary)
        {
            const float momentaryDesired = clampGain(input.targetDb - input.momentaryDb);
            const float allowed = std::min(momentaryDesired, lastGainDb);
            // sin ganancia previa (lastGainDb==0 por reset inicial) esto permite bajar pero no subir
            lastGainDb = allowed;
            // no fijar referencia aún: esperar short-term para modo normal
            out.desiredGainDb = lastGainDb;
            out.referenceInputDb = referenceInputDb;
            return out;
        }

        out.desiredGainDb = lastGainDb;
        return out;
    }

private:
    float clampGain(float gainDb) const
    {
        return std::clamp(gainDb, -config.maxGainDb, config.maxGainDb);
    }

    AutoGainControllerConfig config;
    float lastGainDb = 0.0f;
    float referenceInputDb = -100.0f;
    bool hasReference = false;
    float bigChangeAccumSeconds = 0.0f;
};
