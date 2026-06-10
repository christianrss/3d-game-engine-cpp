#include "camera.hpp"

#include <algorithm>
#include <cmath>

namespace engine::math {

namespace {
constexpr float kPitchLimit = glm::radians(89.0f);
}

void Camera::rotate(float deltaYaw, float deltaPitch) {
    yaw += deltaYaw;
    pitch = std::clamp(pitch + deltaPitch, -kPitchLimit, kPitchLimit);
}

void Camera::lookAt(const Vec3& target) {
    const Vec3 dir = normalize(target - position);
    pitch = std::asin(std::clamp(dir.y, -1.0f, 1.0f));
    yaw = std::atan2(dir.z, dir.x);
}

Vec3 Camera::forward() const {
    const float cosPitch = std::cos(pitch);
    return normalize(Vec3{
        std::cos(yaw) * cosPitch,
        std::sin(pitch),
        std::sin(yaw) * cosPitch,
    });
}

Vec3 Camera::right() const {
    return normalize(cross(forward(), Vec3(0.0f, 1.0f, 0.0f)));
}

Vec3 Camera::up() const {
    return cross(right(), forward());
}

Mat4 Camera::viewMatrix() const {
    return glm::lookAt(position, position + forward(), Vec3(0.0f, 1.0f, 0.0f));
}

Mat4 Camera::projectionMatrix(float aspect) const {
    if (projection == ProjectionType::Orthographic) {
        const float h = 10.0f;
        const float w = h * aspect;
        return glm::ortho(-w, w, -h, h, nearPlane, farPlane);
    }
    return glm::perspective(fovY, aspect, nearPlane, farPlane);
}

Mat4 Camera::viewProjection(float aspect) const {
    return projectionMatrix(aspect) * viewMatrix();
}

} // namespace engine::math
