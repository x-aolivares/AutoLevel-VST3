#pragma once

namespace AutoGainConstants
{
inline constexpr float kDefaultTargetDb = -15.0f;
inline constexpr float kMinTargetDb = -40.0f;
inline constexpr float kMaxTargetDb = -6.0f;

inline constexpr float kMaxGainDb = 24.0f;
inline constexpr float kSilenceGateDb = -60.0f; // entrada por debajo de esto: gate

inline constexpr float kShortTermWindowSeconds = 3.0f;
inline constexpr float kMomentaryWindowSeconds = 0.4f;
inline constexpr float kMeterBlockSeconds = 0.1f;

inline constexpr float kIncreaseSlowSeconds = 5.0f;
inline constexpr float kIncreaseMediumSeconds = 3.0f;
inline constexpr float kIncreaseFastSeconds = 1.0f;
inline constexpr float kDecreaseFastSeconds = 1.0f; // bajar siempre rápido

// Cambio grande: diferencia > umbral sostenida durante tiempo mínimo.
inline constexpr float kBigChangeThresholdLu = 6.0f;
inline constexpr float kBigChangeSustainSeconds = 1.0f;

// Excepción de seguridad: si la salida prevista supera el objetivo por más de este margen, bajar ya.
inline constexpr float kOvershootSafetyLu = 6.0f;
}
