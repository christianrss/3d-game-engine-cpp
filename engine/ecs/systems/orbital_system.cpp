#include "orbital_system.hpp"

#include "engine/ecs/components.hpp"
#include "engine/math/orbital.hpp"

namespace engine::ecs::systems {

void OrbitalSystem::update(World& world, float dt) {
    auto& orbitals = world.components<OrbitalBodyComponent>();
    auto& transforms = world.components<TransformComponent>();

    for (const EntityId id : orbitals.entities()) {
        auto* orbital = orbitals.get(id);
        auto* transform = transforms.get(id);
        if (!orbital || !transform) continue;

        orbital->elapsedTime += dt;
        const math::Vec3 pos = math::orbitalPosition(orbital->elements, orbital->elapsedTime);
        transform->world.position = pos;
        transform->local.position = pos;
    }
}

} // namespace engine::ecs::systems
