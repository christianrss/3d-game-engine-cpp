#pragma once

#include "types.hpp"

namespace engine::math {

/// @brief Transformação local: posição + rotação + escala.
/// A matriz world é T * R * S (padrão graphics).
struct Transform {
    Vec3 position{0.0f};
    Quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    Vec3 scale{1.0f};

    [[nodiscard]] Mat4 matrix() const;
    [[nodiscard]] Mat4 inverseMatrix() const;

    /// Combina dois transforms (this * child em espaço local).
    [[nodiscard]] Transform combine(const Transform& child) const;

    static Transform lerp(const Transform& a, const Transform& b, float t);
};

} // namespace engine::math
