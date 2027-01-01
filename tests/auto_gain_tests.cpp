#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

#include "../src/dsp/AutoGainController.h"

static bool approx(float a, float b, float eps = 0.1f)
{
    return std::fabs(a - b) <= eps;
}

struct SimResult
{
    float maxGainDb = -1000.0f;
    float minGainDb = 1000.0f;
    float finalGainDb = 0.0f;
    float maxPredictedOutputDb = -1000.0f;
};

static SimResult simulate(
    AutoGainController& controller,
    const std::vector<float>& levelsDb,
    float targetDb,
    float dtSeconds,
    bool hasShortTerm = true,
    bool hasMomentary = true)
{
    SimResult r;
    float currentGainDb = controller.getLastGainDb();

    for (float level : levelsDb)
    {
        AutoGainInput in;
        in.targetDb = targetDb;
        in.shortTermDb = level;
        in.momentaryDb = level;
        in.hasShortTerm = hasShortTerm;
        in.hasMomentary = hasMomentary;
        in.transportRunning = true;
        in.blockSignalPresent = level > -60.0f;
        in.fixEnabled = false;
        in.currentGainDb = currentGainDb;
        in.dtSeconds = dtSeconds;

        auto out = controller.process(in);
        // model smoothing asymmetrically: decrease fast (1s), increase slow (5s)
        const float speed = (out.desiredGainDb < currentGainDb) ? 1.0f : 5.0f;
        const float coeff = 1.0f - std::exp(-dtSeconds / speed);
        currentGainDb += (out.desiredGainDb - currentGainDb) * coeff;

        const float predictedOutput = level + currentGainDb;
        r.maxGainDb = std::max(r.maxGainDb, currentGainDb);
        r.minGainDb = std::min(r.minGainDb, currentGainDb);
        r.maxPredictedOutputDb = std::max(r.maxPredictedOutputDb, predictedOutput);
    }

    r.finalGainDb = currentGainDb;
    return r;
}

static void test_jump_quiet_to_loud()
{
    // -30 a -10, objetivo -20 => ganancia debe bajar rápido.
    AutoGainController c;
    c.reset(0.0f);

    std::vector<float> levels;
    for (int i = 0; i < 50; ++i) levels.push_back(-30.0f); // 5s estable
    for (int i = 0; i < 50; ++i) levels.push_back(-10.0f); // salto a fuerte

    auto r = simulate(c, levels, -20.0f, 0.1f);
    std::cout << "jump_quiet_to_loud finalGain=" << r.finalGainDb
              << " maxPredictedOutput=" << r.maxPredictedOutputDb << "\n";

    // Debe terminar cerca de -10 dB de ganancia (-20 - (-10)).
    assert(r.finalGainDb < -7.0f);
    assert(r.finalGainDb > -13.0f);
    // Hay overshoot inicial inevitable (sin limitador), pero la corrección rápida debe actuar.
    assert(r.maxPredictedOutputDb < 2.0f);
}

static void test_jump_loud_to_quiet()
{
    // -10 a -30, objetivo -20 => subir gradual, sin salto/clic.
    AutoGainController c;
    c.reset(0.0f);

    std::vector<float> levels;
    for (int i = 0; i < 50; ++i) levels.push_back(-10.0f);  // estabiliza
    for (int i = 0; i < 150; ++i) levels.push_back(-30.0f); // salto a bajo (15s, subida lenta 5s)

    auto r = simulate(c, levels, -20.0f, 0.1f);
    std::cout << "jump_loud_to_quiet finalGain=" << r.finalGainDb
              << " minGain=" << r.minGainDb << " maxGain=" << r.maxGainDb << "\n";

    // Debe terminar cerca de +10 dB (subida gradual).
    assert(r.finalGainDb > 7.0f);
    assert(r.finalGainDb < 13.0f);
    // No debe bajar de forma brusca por debajo de -12 dB (no hay razón para bajar).
    assert(r.minGainDb > -12.0f);
}

static void test_silence_between_segments()
{
    // Silencio entre dos tramos: congela ganancia y no contamina medición.
    AutoGainController c;
    c.reset(0.0f);

    // Tramo 1
    for (int i = 0; i < 40; ++i)
    {
        AutoGainInput in;
        in.targetDb = -20.0f;
        in.shortTermDb = -30.0f;
        in.momentaryDb = -30.0f;
        in.hasShortTerm = true;
        in.hasMomentary = true;
        in.transportRunning = true;
        in.blockSignalPresent = true;
        in.currentGainDb = c.getLastGainDb();
        in.dtSeconds = 0.1f;
        c.process(in);
    }
    const float gainAfterFirst = c.getLastGainDb();
    std::cout << "silence: gainAfterFirst=" << gainAfterFirst << "\n";
    assert(gainAfterFirst > 5.0f);

    // Silencio (gate)
    for (int i = 0; i < 30; ++i)
    {
        AutoGainInput in;
        in.targetDb = -20.0f;
        in.shortTermDb = -80.0f;
        in.momentaryDb = -80.0f;
        in.hasShortTerm = true;
        in.hasMomentary = true;
        in.transportRunning = true;
        in.blockSignalPresent = false;
        in.currentGainDb = gainAfterFirst;
        in.dtSeconds = 0.1f;
        auto out = c.process(in);
        assert(out.gateHold == true);
        assert(approx(out.desiredGainDb, gainAfterFirst, 0.01f));
    }

    const float gainAfterSilence = c.getLastGainDb();
    std::cout << "silence: gainAfterSilence=" << gainAfterSilence << "\n";
    assert(approx(gainAfterSilence, gainAfterFirst, 0.01f));
}

static void test_reload_state()
{
    AutoGainController c;
    c.reset(-6.5f);
    assert(approx(c.getLastGainDb(), -6.5f, 0.001f));

    // Sin señal, debe mantener.
    AutoGainInput in;
    in.targetDb = -20.0f;
    in.shortTermDb = -100.0f;
    in.momentaryDb = -100.0f;
    in.hasShortTerm = false;
    in.hasMomentary = false;
    in.transportRunning = false;
    in.blockSignalPresent = false;
    in.currentGainDb = -6.5f;
    in.dtSeconds = 0.1f;
    auto out = c.process(in);
    std::cout << "reload: desired=" << out.desiredGainDb << "\n";
    assert(approx(out.desiredGainDb, -6.5f, 0.001f));
}

static void test_rhythmic_hits_and_gaps()
{
    // Señal rítmica (golpes y huecos): ganancia no debe oscilar más de 1 dB.
    AutoGainController c;
    c.reset(0.0f);

    // Estabiliza primero con señal continua.
    for (int i = 0; i < 60; ++i)
    {
        AutoGainInput in;
        in.targetDb = -20.0f;
        in.shortTermDb = -24.0f;
        in.momentaryDb = -24.0f;
        in.hasShortTerm = true;
        in.hasMomentary = true;
        in.transportRunning = true;
        in.blockSignalPresent = true;
        in.currentGainDb = c.getLastGainDb();
        in.dtSeconds = 0.1f;
        c.process(in);
    }

    float currentGainDb = c.getLastGainDb();
    float minGain = currentGainDb;
    float maxGain = currentGainDb;

    // Alterna golpe (-24) y hueco (silencio) cada 200ms por 10s.
    for (int i = 0; i < 100; ++i)
    {
        const bool hit = (i % 4 < 2); // 200ms on, 200ms off
        AutoGainInput in;
        in.targetDb = -20.0f;
        in.shortTermDb = -24.0f;
        in.momentaryDb = hit ? -24.0f : -80.0f;
        in.hasShortTerm = true;
        in.hasMomentary = true;
        in.transportRunning = true;
        in.blockSignalPresent = hit;
        in.currentGainDb = currentGainDb;
        in.dtSeconds = 0.1f;

        auto out = c.process(in);
        // Solo aplicar cambios cuando no está gateado; en gate se mantiene.
        if (!out.gateHold)
        {
            const float speed = (out.desiredGainDb < currentGainDb) ? 1.0f : 5.0f;
            const float coeff = 1.0f - std::exp(-in.dtSeconds / speed);
            currentGainDb += (out.desiredGainDb - currentGainDb) * coeff;
        }

        minGain = std::min(minGain, currentGainDb);
        maxGain = std::max(maxGain, currentGainDb);
    }

    std::cout << "rhythmic: minGain=" << minGain << " maxGain=" << maxGain
              << " delta=" << (maxGain - minGain) << "\n";
    assert((maxGain - minGain) <= 1.0f);
}

int main()
{
    test_jump_quiet_to_loud();
    test_jump_loud_to_quiet();
    test_silence_between_segments();
    test_reload_state();
    test_rhythmic_hits_and_gaps();
    std::cout << "ALL TESTS PASSED\n";
    return 0;
}
