#include "character_system.hpp"

#include "engine/audio/audio_system.hpp"
#include "engine/ecs/components.hpp"
#include "engine/render/vfx/particle_system.hpp"
#include "engine/math/orbital.hpp"
#include "engine/math/terrain_height.hpp"

#include <cmath>
#include <glm/glm.hpp>

namespace engine::ecs::systems {

CharacterSystem::CharacterSystem(platform::InputMap& input, physics::PhysicsWorld& physics, math::Camera& camera,
                                 physics::BodyId playerBody, audio::AudioSystem& audio,
                                 render::vfx::ParticleSystem& particles)
    : m_input(input)
    , m_physics(physics)
    , m_camera(camera)
    , m_playerBody(playerBody)
    , m_audio(audio)
    , m_particles(particles) {}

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

        math::Vec3 velocity = m_physics.getBodyVelocity(m_playerBody);
        const bool moving = glm::length(move) > 0.0f;
        ctrl->isMoving = moving;
        if (moving) {
            move = math::normalize(math::Vec3(move.x, 0.0f, move.z));
            const float speed = m_input.isActionDown(platform::Action::Sprint) ? ctrl->sprintSpeed : ctrl->walkSpeed;
            velocity.x = move.x * speed;
            velocity.z = move.z * speed;
            const float stepRate = m_input.isActionDown(platform::Action::Sprint) ? 2.8f : 2.0f;
            ctrl->bobPhase += dt * stepRate;
            if (ctrl->onGround) {
                ctrl->footstepTimer -= dt;
                if (ctrl->footstepTimer <= 0.0f) {
                    m_audio.playFootstep();
                    m_particles.emit(render::vfx::ParticleType::Dust, transform->world.position,
                                     {-move.x * 0.3f, 0.4f, -move.z * 0.3f}, 4);
                    ctrl->footstepTimer = m_input.isActionDown(platform::Action::Sprint) ? 0.32f : 0.48f;
                }
            }
        } else {
            velocity.x = 0.0f;
            velocity.z = 0.0f;
            ctrl->bobPhase += dt * 1.2f;
        }
        m_physics.setBodyLinearVelocity(m_playerBody, velocity);

        if (auto* vm = world.components<ViewModelComponent>().get(id)) {
            vm->swayRoll = m_input.mouseDeltaX() * 0.0015f;
            vm->swayPitch = m_input.mouseDeltaY() * 0.001f;
        }

        if (m_input.wasActionPressed(platform::Action::Jump) && ctrl->onGround) {
            m_physics.applyImpulse(m_playerBody, {0.0f, ctrl->jumpSpeed * 80.0f, 0.0f});
            ctrl->onGround = false;
        }

        m_camera.rotate(m_input.mouseDeltaX() * 0.002f, m_input.mouseDeltaY() * 0.002f);
        (void)dt;
    }
}

void CharacterSystem::syncFromPhysics(World& world) {
    auto& controllers = world.components<CharacterControllerComponent>();
    auto& transforms = world.components<TransformComponent>();

    for (const EntityId id : controllers.entities()) {
        auto* ctrl = controllers.get(id);
        auto* transform = transforms.get(id);
        if (!ctrl || !transform) continue;

        math::Vec3 bodyPos = m_physics.getBodyPosition(m_playerBody);
        const math::Vec3 vel = m_physics.getBodyVelocity(m_playerBody);

        const float groundY = math::sampleTerrainHeight(bodyPos.x, bodyPos.z) + 0.9f;
        if (bodyPos.y < groundY + 0.05f) {
            bodyPos.y = groundY;
            m_physics.setBodyPosition(m_playerBody, bodyPos);
            if (vel.y < 0.0f) {
                m_physics.setBodyLinearVelocity(m_playerBody, {vel.x, 0.0f, vel.z});
            }
        }

        transform->world.position = {bodyPos.x, bodyPos.y - 0.9f, bodyPos.z};
        transform->local.position = transform->world.position;
        m_camera.position = transform->world.position + math::Vec3(0.0f, 1.7f, 0.0f);

        ctrl->onGround = bodyPos.y <= groundY + 0.15f && std::abs(vel.y) < 0.6f;
    }
}

} // namespace engine::ecs::systems
