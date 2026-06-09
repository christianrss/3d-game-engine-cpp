#include "character_system.hpp"

#include "engine/ecs/components.hpp"
#include "engine/math/orbital.hpp"

#include <glm/glm.hpp>

namespace engine::ecs::systems {

CharacterSystem::CharacterSystem(platform::InputMap& input, physics::PhysicsWorld& physics, math::Camera& camera,
                               physics::BodyId playerBody)
    : m_input(input)
    , m_physics(physics)
    , m_camera(camera)
    , m_playerBody(playerBody) {}

void CharacterSystem::update(World& world, float dt) {
    auto& controllers = world.components<CharacterControllerComponent>();
    auto& transforms = world.components<TransformComponent>();

    for (const EntityId id : controllers.entities()) {
        auto* ctrl = controllers.get(id);
        auto* transform = transforms.get(id);
        if (!ctrl || !transform) continue;

        math::Vec3 move{0.0f};
        if (m_input.isActionDown(platform::Action::MoveForward)) move += m_camera.forward();
        if (m_input.isActionDown(platform::Action::MoveBackward)) move -= m_camera.forward();
        if (m_input.isActionDown(platform::Action::MoveLeft)) move -= m_camera.right();
        if (m_input.isActionDown(platform::Action::MoveRight)) move += m_camera.right();

        if (glm::length(move) > 0.0f) {
            move = math::normalize(math::Vec3(move.x, 0.0f, move.z));
            const float speed = m_input.isActionDown(platform::Action::Sprint) ? ctrl->sprintSpeed : ctrl->walkSpeed;
            transform->world.position += move * speed * dt;
        }

        if (m_input.wasActionPressed(platform::Action::Jump) && ctrl->onGround) {
            m_physics.applyImpulse(m_playerBody, {0.0f, ctrl->jumpSpeed * 80.0f, 0.0f});
            ctrl->onGround = false;
        }

        m_camera.position = transform->world.position + math::Vec3(0.0f, 1.7f, 0.0f);
        m_camera.rotate(m_input.mouseDeltaX() * 0.002f, m_input.mouseDeltaY() * 0.002f);
        transform->local.position = transform->world.position;
    }
}

} // namespace engine::ecs::systems
