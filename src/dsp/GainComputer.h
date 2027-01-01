#pragma once

#include <algorithm>
#include <cmath>

class GainComputer
{
public:
    void setTargetDb(float newTargetDb) { targetDb = newTargetDb; }
    void setMaxGainDb(float newMaxGainDb) { maxGainDb = std::abs(newMaxGainDb); }

    float getTargetDb() const { return targetDb; }
    float getMaxGainDb() const { return maxGainDb; }

    // signalPresent: false cuando silencio o por debajo de -60 dB.
    float computeDb(float measuredLevelDb, bool signalPresent)
    {
        if (!signalPresent)
            return lastGainDb;

        const float raw = targetDb - measuredLevelDb;
        lastGainDb = std::clamp(raw, -maxGainDb, maxGainDb);
        return lastGainDb;
    }

    float getLastGainDb() const { return lastGainDb; }
    void setLastGainDb(float db) { lastGainDb = std::clamp(db, -maxGainDb, maxGainDb); }

private:
    float targetDb = -15.0f;
    float maxGainDb = 24.0f;
    float lastGainDb = 0.0f;
};
