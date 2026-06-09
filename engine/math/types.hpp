#pragma once

#define GLM_ENABLE_EXPERIMENTAL

/// @brief Wrappers didáticos sobre glm.
/// Cada tipo documenta a convenção usada na engine (coluna-major, mão direita, Y-up).
/// Ver docs/pt-BR/02-matematica.md

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

namespace engine::math {

using Vec2 = glm::vec2;
using Vec3 = glm::vec3;
using Vec4 = glm::vec4;
using Mat3 = glm::mat3;
using Mat4 = glm::mat4;
using Quat = glm::quat;

/// Ângulos em radianos.
inline float radians(float degrees) { return glm::radians(degrees); }
inline float degrees(float radians) { return glm::degrees(radians); }

inline Vec3 normalize(const Vec3& v) { return glm::normalize(v); }
inline float dot(const Vec3& a, const Vec3& b) { return glm::dot(a, b); }
inline Vec3 cross(const Vec3& a, const Vec3& b) { return glm::cross(a, b); }

} // namespace engine::math
