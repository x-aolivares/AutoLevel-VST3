#include <cmath>
#include <iostream>
#include <algorithm>

// Test independiente de la lógica de suavizado asimétrico.
// Simula: audio bajo (-30 dB) seguido de audio fuerte (-10 dB), objetivo -20 dB.
// Mide cuánto se pasa la ganancia/salida.

struct SimpleSmoother
{
    double sampleRate = 48000.0;
    double increaseSeconds = 5.0;
    double decreaseSeconds = 1.0;
    double current = 1.0;
    double target = 1.0;

    double coeff(double seconds) const
    {
        const double samples = seconds * sampleRate;
        return 1.0 - std::exp(-1.0 / std::max(1.0, samples));
    }

    double next()
    {
        const double c = (target < current) ? coeff(decreaseSeconds) : coeff(increaseSeconds);
        current += (target - current) * c;
        return current;
    }
};

static double dbToLin(double db) { return std::pow(10.0, db / 20.0); }
static double linToDb(double lin) { return 20.0 * std::log10(std::max(1e-12, lin)); }

int main()
{
    const double targetDb = -20.0;
    const double lowDb = -30.0;   // audio bajo
    const double loudDb = -10.0;  // audio fuerte

    SimpleSmoother s;
    s.current = 1.0;
    s.target = 1.0;

    const int sr = 48000;
    const int lowSeconds = 10;
    const int loudSeconds = 10;

    double maxOutputDb = -200.0;

    // Fase 1: audio bajo (debe subir ganancia hasta +10 dB)
    for (int i = 0; i < sr * lowSeconds; ++i)
    {
        const double desiredGainDb = std::clamp(targetDb - lowDb, -24.0, 24.0); // +10
        s.target = dbToLin(desiredGainDb);
        const double gain = s.next();
        const double outDb = lowDb + linToDb(gain);
        if (outDb > maxOutputDb) maxOutputDb = outDb;
    }

    const double gainAfterLowDb = linToDb(s.current);
    std::cout << "Ganancia tras audio bajo: " << gainAfterLowDb << " dB (esperado ~+10 dB)\n";

    // Fase 2: audio fuerte (debe bajar ganancia rápido hasta -10 dB)
    double maxOutputDuringLoudDb = -200.0;
    for (int i = 0; i < sr * loudSeconds; ++i)
    {
        const double desiredGainDb = std::clamp(targetDb - loudDb, -24.0, 24.0); // -10
        s.target = dbToLin(desiredGainDb);
        const double gain = s.next();
        const double outDb = loudDb + linToDb(gain);
        if (outDb > maxOutputDuringLoudDb) maxOutputDuringLoudDb = outDb;
    }

    const double gainAfterLoudDb = linToDb(s.current);
    std::cout << "Max salida durante audio fuerte: " << maxOutputDuringLoudDb << " dB (objetivo -20 dB)\n";
    std::cout << "Ganancia tras audio fuerte: " << gainAfterLoudDb << " dB (esperado ~-10 dB)\n";
    std::cout << "Overshoot sobre objetivo: " << (maxOutputDuringLoudDb - targetDb) << " dB\n";

    // Criterio: con bajada rápida de 1 s, el overshoot debe ser limitado.
    if (maxOutputDuringLoudDb - targetDb > 6.0)
    {
        std::cout << "FAIL: overshoot excesivo\n";
        return 1;
    }

    std::cout << "PASS\n";
    return 0;
}
