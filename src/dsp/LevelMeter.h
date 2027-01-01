#pragma once

#include <cstddef>

// Fase 2: medición de nivel sobre una COPIA de la señal (nunca sobre la salida).
// - LUFS: ITU-R BS.1770, ventana short-term 3 s (p. ej. libebur128).
// - RMS: ventana 3 s.
// Debe ser seguro para el hilo de audio: sin alloc/locks/disco tras prepare().
class LevelMeter
{
public:
    enum class Mode
    {
        Lufs,
        Rms
    };

    void prepare(double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    // Recibe la señal para medir (copia/lectura). No modifica el buffer de salida.
    void pushBlock(const float* const* channels, int numChannels, int numSamples);

    float getMeasuredLevelDb() const;

private:
    Mode mode = Mode::Lufs;
    double sampleRate = 44100.0;
    int windowSamples = 0;
};
