#pragma once

#include "engine/ecs/world.hpp"
#include "engine/platform/input.hpp"

namespace engine::ecs::systems {

class WeaponSystem final : public ISystem {
public:
    explicit WeaponSystem(platform::InputMap& input);
    void update(World& world, float dt) override;

private:
    platform::InputMap& m_input;
};

} // namespace engine::ecs::systems
