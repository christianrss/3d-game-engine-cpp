#pragma once

#include "engine/ecs/world.hpp"

namespace engine::ecs::systems {

/// Atualiza posições de corpos orbitais (Kepler simplificado).
class OrbitalSystem final : public ISystem {
public:
    void update(World& world, float dt) override;
};

} // namespace engine::ecs::systems
