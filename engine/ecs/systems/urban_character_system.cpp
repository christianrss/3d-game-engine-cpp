#include "urban_character_system.hpp"

#include "engine/ecs/components.hpp"
#include "engine/math/urban_height.hpp"

#include <cmath>
#include <glm/glm.hpp>

namespace engine::ecs::systems {

UrbanCharacterSystem::UrbanCharacterSystem(platform::InputMap& input, physics::PhysicsWorld& physics,
                                           math::Camera& camera, physics::BodyId playerBody)
    : m_input(input), m_physics(physics), m_camera(camera), m_playerBody(playerBody) {}

void UrbanCharacterSystem::update(World& world, float dt) {
    auto& controllers = world.components<CharacterControllerComponent>();
    auto& vehicles = world.components<GroundVehicleComponent>();

    for (const EntityId id : controllers.entities()) {
        if (!world.getComponent<PlayerTag>(ecs::Entity{id})) continue;
        auto* ctrl = controllers.get(id);
        if (!ctrl) continue;

        for (const EntityId vehicleId : vehicles.entities()) {
            auto* vehicle = vehicles.get(vehicleId);
            if (vehicle && vehicle->playerControlled && vehicle->occupied) {
                return;
            }
        }

        math::Vec3 move{0.0f};
        if (m_input.isActionDown(platform::Action::MoveForward)) move += m_camera.forward();
        if (m_input.isActionDown(platform::Action::MoveBackward)) move -= m_camera.forward();
        if (m_input.isActionDown(platform::Action::MoveLeft)) move -= m_camera.right();
        if (m_input.isActionDown(platform::Action::MoveRight)) move += m_camera.right();

        math::Vec3 velocity = m_physics.getBodyVelocity(m_playerBody);
        if (glm::length(move) > 0.0f) {
            move = glm::normalize(math::Vec3(move.x, 0.0f, move.z));
            const float speed = m_input.isActionDown(platform::Action::Sprint) ? ctrl->sprintSpeed : ctrl->walkSpeed;
            velocity.x = move.x * speed;
            velocity.z = move.z * speed;
            ctrl->isMoving = true;
        } else {
            velocity.x = 0.0f;
            velocity.z = 0.0f;
            ctrl->isMoving = false;
        }
        m_physics.setBodyLinearVelocity(m_playerBody, velocity);

        if (m_input.wasActionPressed(platform::Action::Jump) && ctrl->onGround) {
            m_physics.applyImpulse(m_playerBody, {0.0f, ctrl->jumpSpeed * 70.0f, 0.0f});
            ctrl->onGround = false;
        }

        m_camera.rotate(m_input.mouseDeltaX() * 0.002f, m_input.mouseDeltaY() * 0.002f);
        (void)dt;
    }
}

void UrbanCharacterSystem::syncFromPhysics(World& world) {
    auto& controllers = world.components<CharacterControllerComponent>();
    auto& transforms = world.components<TransformComponent>();
    auto& vehicles = world.components<GroundVehicleComponent>();

    for (const EntityId id : controllers.entities()) {
        if (!world.getComponent<PlayerTag>(ecs::Entity{id})) continue;
        auto* ctrl = controllers.get(id);
        auto* transform = transforms.get(id);
        if (!ctrl || !transform) continue;

        bool inVehicle = false;
        for (const EntityId vehicleId : vehicles.entities()) {
            auto* vehicle = vehicles.get(vehicleId);
            if (vehicle && vehicle->playerControlled && vehicle->occupied) {
                inVehicle = true;
                break;
            }
        }
        if (inVehicle) continue;

        math::Vec3 bodyPos = m_physics.getBodyPosition(m_playerBody);
        const math::Vec3 vel = m_physics.getBodyVelocity(m_playerBody);
        const float groundY = math::sampleUrbanHeight(bodyPos.x, bodyPos.z) + 0.9f;
        if (bodyPos.y < groundY + 0.05f) {
            bodyPos.y = groundY;
            m_physics.setBodyPosition(m_playerBody, bodyPos);
            if (vel.y < 0.0f) {
                m_physics.setBodyLinearVelocity(m_playerBody, {vel.x, 0.0f, vel.z});
            }
        }

        transform->world.position = {bodyPos.x, bodyPos.y - 0.9f, bodyPos.z};
        transform->local.position = transform->world.position;
        m_camera.position = transform->world.position + math::Vec3(0.0f, 1.65f, 0.0f);
        ctrl->onGround = bodyPos.y <= groundY + 0.15f && std::abs(vel.y) < 0.6f;
    }
}

} // namespace engine::ecs::systems
