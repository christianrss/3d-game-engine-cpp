#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "engine/math/orbital.hpp"

using namespace engine::math;
using Catch::Matchers::WithinAbs;

TEST_CASE("Lunar gravity constant", "[orbital]") {
    REQUIRE_THAT(kLunarGravity, WithinAbs(1.62f, 0.001f));
}

TEST_CASE("Orbital position changes over time", "[orbital]") {
    OrbitalElements moon;
    moon.semiMajorAxis = 1000.0f;
    moon.periodSeconds = 100.0f;
    moon.eccentricity = 0.0f;

    const Vec3 p0 = orbitalPosition(moon, 0.0);
    const Vec3 p1 = orbitalPosition(moon, 25.0);
    REQUIRE((p0.x != p1.x || p0.z != p1.z));
}

TEST_CASE("Circular orbit stays near semi-major axis", "[orbital]") {
    OrbitalElements orbit;
    orbit.semiMajorAxis = 500.0f;
    orbit.eccentricity = 0.0f;
    orbit.periodSeconds = 60.0f;

    const Vec3 pos = orbitalPosition(orbit, 15.0);
    const float radius = glm::length(pos - orbit.focusPosition);
    REQUIRE_THAT(radius, WithinAbs(500.0f, 5.0f));
}
