#include "pedestrian_system.hpp"

#include "engine/ecs/components.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace engine::ai {

void PedestrianSystem::update(ecs::World& world, float dt) {
    auto& agents = world.components<ecs::PedestrianAgentComponent>();
    auto& transforms = world.components<ecs::TransformComponent>();

    for (const ecs::EntityId id : agents.entities()) {
        auto* agent = agents.get(id);
        auto* transform = transforms.get(id);
        if (!agent || !transform || agent->waypoints.size() < 2) continue;

        if (agent->idleTimer > 0.0f) {
            agent->idleTimer -= dt;
            continue;
        }

        const math::Vec3 target = agent->waypoints[agent->waypointIndex];
        math::Vec3 pos = transform->world.position;
        math::Vec3 toTarget{target.x - pos.x, 0.0f, target.z - pos.z};
        const float dist = glm::length(toTarget);
        if (dist < 0.8f) {
            agent->waypointIndex = (agent->waypointIndex + 1) % agent->waypoints.size();
            agent->idleTimer = 1.5f;
            continue;
        }

        toTarget = glm::normalize(toTarget);
        pos += toTarget * agent->walkSpeed * dt;
        transform->world.position = pos;
        transform->world.rotation =
            glm::angleAxis(std::atan2(toTarget.x, toTarget.z), math::Vec3(0.0f, 1.0f, 0.0f));
    }
}

} // namespace engine::ai
