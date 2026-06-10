#include "traffic_system.hpp"

#include "engine/ecs/components.hpp"

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace engine::ai {

void TrafficSystem::update(ecs::World& world, float dt) {
    auto& agents = world.components<ecs::TrafficAgentComponent>();
    auto& vehicles = world.components<ecs::GroundVehicleComponent>();
    auto& transforms = world.components<ecs::TransformComponent>();

    for (const ecs::EntityId id : agents.entities()) {
        auto* agent = agents.get(id);
        auto* vehicle = vehicles.get(id);
        auto* transform = transforms.get(id);
        if (!agent || !vehicle || !transform || agent->waypoints.size() < 2) continue;

        const math::Vec3 target = agent->waypoints[agent->waypointIndex];
        math::Vec3 pos = transform->world.position;
        math::Vec3 toTarget{target.x - pos.x, 0.0f, target.z - pos.z};
        const float dist = glm::length(toTarget);
        if (dist < 3.0f) {
            agent->waypointIndex = (agent->waypointIndex + 1) % agent->waypoints.size();
            continue;
        }

        toTarget = glm::normalize(toTarget);
        vehicle->yaw = std::atan2(toTarget.x, toTarget.z);
        vehicle->speed = agent->cruiseSpeed;
        m_physics.setBodyRotationYaw(vehicle->bodyId, vehicle->yaw);

        math::Vec3 vel = toTarget * vehicle->speed;
        m_physics.setBodyLinearVelocity(vehicle->bodyId, vel);

        pos += vel * dt;
        pos.y = 0.55f;
        m_physics.setBodyPosition(vehicle->bodyId, pos);
        transform->world.position = {pos.x, pos.y - 0.55f, pos.z};
        transform->world.rotation = glm::angleAxis(vehicle->yaw, math::Vec3(0.0f, 1.0f, 0.0f));
    }
}

} // namespace engine::ai
