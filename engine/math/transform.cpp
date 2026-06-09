#include "transform.hpp"

namespace engine::math {

Mat4 Transform::matrix() const {
    const Mat4 t = glm::translate(Mat4(1.0f), position);
    const Mat4 r = glm::mat4_cast(rotation);
    const Mat4 s = glm::scale(Mat4(1.0f), scale);
    return t * r * s;
}

Mat4 Transform::inverseMatrix() const {
    return glm::inverse(matrix());
}

Transform Transform::combine(const Transform& child) const {
    Transform result;
    result.position = position + rotation * (scale * child.position);
    result.rotation = glm::normalize(rotation * child.rotation);
    result.scale = scale * child.scale;
    return result;
}

Transform Transform::lerp(const Transform& a, const Transform& b, float t) {
    Transform result;
    result.position = glm::mix(a.position, b.position, t);
    result.rotation = glm::normalize(glm::slerp(a.rotation, b.rotation, t));
    result.scale = glm::mix(a.scale, b.scale, t);
    return result;
}

} // namespace engine::math
