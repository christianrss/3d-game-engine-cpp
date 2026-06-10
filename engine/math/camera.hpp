#pragma once

#include "transform.hpp"

namespace engine::math {

enum class ProjectionType { Perspective, Orthographic };

/// @brief Câmera FPS com yaw/pitch em radianos.
/// Forward = direção de olhar; right/up derivados por regra da mão direita.
struct Camera {
    Vec3 position{0.0f, 1.7f, 0.0f};
    float yaw = -glm::half_pi<float>();
    float pitch = 0.0f;
    float fovY = radians(70.0f);
    float nearPlane = 0.1f;
    float farPlane = 5000.0f;
    ProjectionType projection = ProjectionType::Perspective;

    void rotate(float deltaYaw, float deltaPitch);
    void lookAt(const Vec3& target);
    [[nodiscard]] Vec3 forward() const;
    [[nodiscard]] Vec3 right() const;
    [[nodiscard]] Vec3 up() const;
    [[nodiscard]] Mat4 viewMatrix() const;
    [[nodiscard]] Mat4 projectionMatrix(float aspect) const;
    [[nodiscard]] Mat4 viewProjection(float aspect) const;
};

} // namespace engine::math
