#pragma once

#include "types.hpp"

namespace engine::math {

/// @brief Órbita Kepleriana simplificada (2 corpos, excentricidade baixa).
/// Ver docs/pt-BR/04-fisica-orbital.md
struct OrbitalElements {
    Vec3 focusPosition{0.0f};   ///< Corpo central (ex.: Terra)
    float semiMajorAxis = 384400000.0f; ///< Metros (Lua)
    float eccentricity = 0.0549f;
    float inclination = 0.0f;
    float periodSeconds = 27.32f * 86400.0f;
    float phaseRadians = 0.0f;
};

/// Posição orbital no instante t (segundos).
[[nodiscard]] Vec3 orbitalPosition(const OrbitalElements& orbit, double timeSeconds);

/// Gravidade lunar padrão (m/s²).
constexpr float kLunarGravity = 1.62f;

/// Gravidade terrestre para referência.
constexpr float kEarthGravity = 9.81f;

} // namespace engine::math
