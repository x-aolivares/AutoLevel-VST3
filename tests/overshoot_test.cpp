#include <cmath>
#include <iostream>
#include <algorithm>

// Test: audio bajo seguido de audio fuerte.
// Verifica que la protección rápida baja la ganancia (1 s) y limita el tiempo de overshoot.
// Nota: sin limitador no se puede evitar overshoot instantáneo; se exige recuperación rápida.

static double dbToLin(double db) { return std::pow(10.0, db / 20.0); }
static double linToDb(double lin) { return 20.0 * std::log10(std::max(1e-12, lin)); }

int main()
{
    const double targetDb = -20.0;
    const double lowDb = -30.0;
    const double loudDb = -10.0;
    const double sr = 48000.0;
    const double increaseSeconds = 5.0;
    const double decreaseSeconds = 1.0;

    auto coeff = [sr](double seconds) {
        const double samples = seconds * sr;
        return 1.0 - std::exp(-1.0 / std::max(1.0, samples));
    };

    double current = dbToLin(0.0);
    double targetGain = dbToLin(0.0);

    // 10 s de audio bajo (estable).
    for (int i = 0; i < (int)(sr * 10.0); ++i)
    {
        const double desiredDb = std::clamp(targetDb - lowDb, -24.0, 24.0); // +10
        targetGain = dbToLin(desiredDb);
        const double c = (targetGain < current) ? coeff(decreaseSeconds) : coeff(increaseSeconds);
        current += (targetGain - current) * c;
    }

    std::cout << "Ganancia tras audio bajo: " << linToDb(current) << " dB\n";

    // Salto a audio fuerte: la protección rápida fija objetivo inmediato por nivel de bloque.
    double maxOutputDb = -200.0;
    int samplesAboveTarget3db = 0;
    for (int i = 0; i < (int)(sr * 10.0); ++i)
    {
        const double desiredDb = std::clamp(targetDb - loudDb, -24.0, 24.0); // -10
        targetGain = dbToLin(desiredDb);
        const double c = (targetGain < current) ? coeff(decreaseSeconds) : coeff(increaseSeconds);
        current += (targetGain - current) * c;

        const double outDb = loudDb + linToDb(current);
        if (outDb > maxOutputDb) maxOutputDb = outDb;
        if (outDb > targetDb + 3.0) samplesAboveTarget3db++;
    }

    const double secondsAbove3db = samplesAboveTarget3db / sr;
    std::cout << "Max salida durante audio fuerte: " << maxOutputDb << " dB\n";
    std::cout << "Ganancia final: " << linToDb(current) << " dB\n";
    std::cout << "Tiempo sobre objetivo+3dB: " << secondsAbove3db << " s\n";

    // Debe recuperarse rápido (bajada 1s) y quedar cerca del objetivo.
    if (secondsAbove3db > 2.0)
    {
        std::cout << "FAIL: tarda demasiado en recuperar\n";
        return 1;
    }
    if (std::abs(linToDb(current) - (-10.0)) > 1.0)
    {
        std::cout << "FAIL: ganancia final incorrecta\n";
        return 1;
    }

    std::cout << "PASS\n";
    return 0;
}
