#pragma once

#include "engine/ecs/world.hpp"
#include "engine/physics/physics_world.hpp"

namespace engine::audio {
class AudioSystem;
}
namespace engine::render::vfx {
class ParticleSystem;
}
namespace engine::script {
class LuaVm;
}

namespace engine::ecs::systems {

class ProjectileSystem final : public ISystem {
public:
    ProjectileSystem(physics::PhysicsWorld& physics, render::vfx::ParticleSystem& particles,
                     audio::AudioSystem& audio, script::LuaVm* lua = nullptr);
    void update(World& world, float dt) override;

private:
    physics::PhysicsWorld& m_physics;
    render::vfx::ParticleSystem& m_particles;
    audio::AudioSystem& m_audio;
    script::LuaVm* m_lua = nullptr;
};

} // namespace engine::ecs::systems
