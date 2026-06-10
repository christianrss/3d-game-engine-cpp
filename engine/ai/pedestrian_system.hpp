#pragma once

#include "engine/ecs/world.hpp"

namespace engine::ai {

class PedestrianSystem : public ecs::ISystem {
public:
    void update(ecs::World& world, float dt) override;
};

} // namespace engine::ai
