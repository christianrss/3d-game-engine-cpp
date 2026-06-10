#pragma once

#include "scene_setup.hpp"

#include "engine/animation/skeletal_animator.hpp"
#include "engine/audio/audio_system.hpp"
#include "engine/core/application.hpp"
#include "engine/ecs/systems/character_system.hpp"
#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/physics/physics_world.hpp"
#include "engine/platform/input.hpp"
#include "engine/platform/window.hpp"
#include "engine/render/passes/deferred_renderer.hpp"
#include "engine/render/passes/post_process.hpp"
#include "engine/render/rt/ray_tracing.hpp"
#include "engine/render/scene_renderer.hpp"
#include "engine/render/shadow_system.hpp"
#include "engine/render/sky_renderer.hpp"
#include "engine/render/vfx/particle_system.hpp"
#include "engine/render/vfx/volumetric_fog.hpp"
#include "engine/script/lua_vm.hpp"
#include "engine/ui/hud_renderer.hpp"

#include <memory>

namespace game::moon {

class MoonGame final : public engine::core::Application {
public:
    using Application::Application;

protected:
    void onInit() override;
    void onUpdate(float dt) override;
    void onRender() override;
    void onShutdown() override;

private:
    void onWindowEvent(const engine::platform::WindowEvent& event) override;

    engine::ecs::World m_world;
    engine::physics::PhysicsWorld m_physics;
    engine::math::Camera m_camera;
    engine::platform::InputMap m_input;
    MoonSceneContext m_scene;

    engine::ecs::systems::CharacterSystem* m_characterSystem = nullptr;
    std::unique_ptr<engine::render::SceneRenderer> m_sceneRenderer;
    std::unique_ptr<engine::render::SkyRenderer> m_sky;
    std::unique_ptr<engine::render::ShadowSystem> m_shadows;
    std::unique_ptr<engine::render::passes::DeferredRenderer> m_deferred;
    std::unique_ptr<engine::render::passes::PostProcessChain> m_post;
    std::unique_ptr<engine::render::rt::RayTracingPass> m_rayTracing;
    std::unique_ptr<engine::render::vfx::ParticleSystem> m_particles;
    std::unique_ptr<engine::render::vfx::VolumetricFog> m_fog;
    engine::animation::SkeletalAnimator m_animator;
    engine::audio::AudioSystem m_audio;
    engine::ui::HudRenderer m_hud;
    engine::script::LuaVm m_lua;

    float m_sceneTime = 0.0f;
    bool m_showMap = false;
    int m_frameWidth = 0;
    int m_frameHeight = 0;
};

} // namespace game::moon
