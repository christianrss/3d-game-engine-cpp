#include "orbital.hpp"

#include <cmath>

namespace engine::math {

Vec3 orbitalPosition(const OrbitalElements& orbit, double timeSeconds) {
    const double meanMotion = (2.0 * 3.14159265358979323846) / orbit.periodSeconds;
    const double meanAnomaly = orbit.phaseRadians + meanMotion * timeSeconds;
    const double e = orbit.eccentricity;

    // Solução iterativa da equação de Kepler: M = E - e*sin(E)
    double eccentricAnomaly = meanAnomaly;
    for (int i = 0; i < 8; ++i) {
        eccentricAnomaly = meanAnomaly + e * std::sin(eccentricAnomaly);
    }

    const double a = orbit.semiMajorAxis;
    const double x = a * (std::cos(eccentricAnomaly) - e);
    const double z = a * (std::sqrt(1.0 - e * e) * std::sin(eccentricAnomaly));

    const float ci = std::cos(orbit.inclination);
    const float si = std::sin(orbit.inclination);

    return orbit.focusPosition + Vec3{
        static_cast<float>(x),
        static_cast<float>(z * si),
        static_cast<float>(z * ci),
    };
}

} // namespace engine::math
