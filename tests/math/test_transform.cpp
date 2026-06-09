#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "engine/math/camera.hpp"
#include "engine/math/transform.hpp"

using namespace engine::math;
using Catch::Matchers::WithinAbs;

TEST_CASE("Transform matrix preserves scale", "[math]") {
    Transform t;
    t.position = Vec3(1.0f, 2.0f, 3.0f);
    t.scale = Vec3(2.0f, 2.0f, 2.0f);

    const Mat4 m = t.matrix();
    const Vec4 scaled = m * Vec4(1.0f, 0.0f, 0.0f, 1.0f);
    REQUIRE_THAT(scaled.x, WithinAbs(3.0f, 0.001f));
}

TEST_CASE("Camera forward points along yaw", "[math]") {
    Camera cam;
    cam.yaw = 0.0f;
    cam.pitch = 0.0f;
    const Vec3 f = cam.forward();
    REQUIRE_THAT(f.x, WithinAbs(1.0f, 0.001f));
    REQUIRE_THAT(f.z, WithinAbs(0.0f, 0.001f));
}

TEST_CASE("Perspective projection finite at near plane", "[math]") {
    Camera cam;
    const Mat4 proj = cam.projectionMatrix(16.0f / 9.0f);
    REQUIRE(proj[0][0] != 0.0f);
    REQUIRE(proj[1][1] != 0.0f);
}
