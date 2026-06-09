#pragma once

#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/platform/input.hpp"

namespace engine::ecs::systems {

class WeaponSystem final : public ISystem {
public:
    WeaponSystem(platform::InputMap& input, math::Camera& camera);
    void update(World& world, float dt) override;

private:
    platform::InputMap& m_input;
    math::Camera& m_camera;
};

} // namespace engine::ecs::systems
