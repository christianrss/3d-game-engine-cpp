#include "urban_vehicle_system.hpp"

#include "engine/ecs/components.hpp"
#include "engine/math/urban_height.hpp"

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace engine::ecs::systems {

UrbanVehicleSystem::UrbanVehicleSystem(platform::InputMap& input, physics::PhysicsWorld& physics,
                                       math::Camera& camera, physics::BodyId playerBody,
                                       ecs::Entity& playerEntity, ecs::Entity& playerVehicle)
    : m_input(input)
    , m_physics(physics)
    , m_camera(camera)
    , m_playerBody(playerBody)
    , m_playerEntity(playerEntity)
    , m_playerVehicle(playerVehicle) {}

void UrbanVehicleSystem::update(World& world, float dt) {
    auto* vehicle = world.getComponent<GroundVehicleComponent>(m_playerVehicle);
    auto* vehicleTransform = world.getComponent<TransformComponent>(m_playerVehicle);
    auto* playerTransform = world.getComponent<TransformComponent>(m_playerEntity);
    auto* hud = world.getComponent<UrbanHudComponent>(m_playerEntity);
    if (!vehicle || !vehicleTransform || !playerTransform) return;

    const math::Vec3 playerPos = playerTransform->world.position;
    const math::Vec3 carPos = vehicleTransform->world.position;
    const float dist = glm::length(math::Vec3(carPos.x - playerPos.x, 0.0f, carPos.z - playerPos.z));

    if (!vehicle->occupied && m_input.wasActionPressed(platform::Action::Interact) && dist < 4.0f) {
        vehicle->occupied = true;
        if (hud) hud->inVehicle = true;
    } else if (vehicle->occupied && m_input.wasActionPressed(platform::Action::Interact)) {
        vehicle->occupied = false;
        vehicle->speed = 0.0f;
        m_physics.setBodyLinearVelocity(vehicle->bodyId, {0.0f, 0.0f, 0.0f});
        const math::Vec3 exitPos = carPos + math::Vec3(2.0f, 0.0f, 0.0f);
        playerTransform->world.position = exitPos;
        m_physics.setBodyPosition(m_playerBody, exitPos + math::Vec3(0.0f, 0.9f, 0.0f));
        if (hud) hud->inVehicle = false;
    }

    if (hud) {
        hud->interactHint = vehicle->occupied ? "E — sair do veículo" : (dist < 4.0f ? "E — entrar no veículo" : "");
        hud->vehicleSpeed = vehicle->occupied ? std::abs(vehicle->speed) : 0.0f;
    }

    if (!vehicle->occupied) return;

    float steerInput = 0.0f;
    float throttle = 0.0f;
    if (m_input.isActionDown(platform::Action::MoveLeft)) steerInput -= 1.0f;
    if (m_input.isActionDown(platform::Action::MoveRight)) steerInput += 1.0f;
    if (m_input.isActionDown(platform::Action::MoveForward)) throttle += 1.0f;
    if (m_input.isActionDown(platform::Action::MoveBackward)) throttle -= 1.0f;

    if (std::abs(vehicle->speed) > 0.5f) {
        vehicle->yaw += steerInput * vehicle->steerSpeed * dt * (vehicle->speed > 0.0f ? 1.0f : -1.0f);
    }
    m_physics.setBodyRotationYaw(vehicle->bodyId, vehicle->yaw);

    if (throttle > 0.0f) {
        vehicle->speed = std::min(vehicle->maxSpeed, vehicle->speed + vehicle->acceleration * dt);
    } else if (throttle < 0.0f) {
        vehicle->speed = std::max(-vehicle->maxSpeed * 0.35f, vehicle->speed - vehicle->brakeForce * dt);
    } else {
        const float drag = vehicle->speed > 0.0f ? -6.0f : 6.0f;
        vehicle->speed += drag * dt;
        if (std::abs(vehicle->speed) < 0.2f) vehicle->speed = 0.0f;
    }

    const float yaw = vehicle->yaw;
    const math::Vec3 forward{std::sin(yaw), 0.0f, std::cos(yaw)};
    math::Vec3 vel = forward * vehicle->speed;
    vel.y = m_physics.getBodyVelocity(vehicle->bodyId).y;
    m_physics.setBodyLinearVelocity(vehicle->bodyId, vel);

    math::Vec3 pos = m_physics.getBodyPosition(vehicle->bodyId);
    pos.y = math::sampleUrbanHeight(pos.x, pos.z) + 0.55f;
    m_physics.setBodyPosition(vehicle->bodyId, pos);
    vehicleTransform->world.position = {pos.x, pos.y - 0.55f, pos.z};
    vehicleTransform->world.rotation = glm::angleAxis(yaw, math::Vec3(0.0f, 1.0f, 0.0f));
}

void UrbanVehicleSystem::syncCamera(World& world) {
    auto* vehicle = world.getComponent<GroundVehicleComponent>(m_playerVehicle);
    auto* vehicleTransform = world.getComponent<TransformComponent>(m_playerVehicle);
    if (!vehicle || !vehicleTransform || !vehicle->occupied) return;

    const float yaw = vehicle->yaw;
    const math::Vec3 forward{std::sin(yaw), 0.0f, std::cos(yaw)};
    const math::Vec3 carPos = vehicleTransform->world.position + math::Vec3(0.0f, 1.0f, 0.0f);
    m_camera.position = carPos - forward * 7.0f + math::Vec3(0.0f, 2.5f, 0.0f);
    m_camera.yaw = std::atan2(forward.x, forward.z);
    m_camera.pitch = -0.18f;
}

} // namespace engine::ecs::systems
