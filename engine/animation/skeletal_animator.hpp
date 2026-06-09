#pragma once

#include "engine/ecs/components.hpp"
#include "engine/ecs/world.hpp"

namespace engine::animation {

/// @brief Reproduz animações glTF em viewmodels (braço/arma FPS).
class SkeletalAnimator {
public:
    void update(ecs::World& world, float dt);

private:
    float m_blendTime = 0.15f;
};

} // namespace engine::animation
