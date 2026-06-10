#pragma once

#include "scene_setup.hpp"

#include "engine/audio/audio_system.hpp"
#include "engine/core/application.hpp"
#include "engine/ecs/systems/stone_character_system.hpp"
#include "engine/ecs/systems/destruction_system.hpp"
#include "engine/ecs/systems/physics_sync_system.hpp"
#include "engine/ecs/systems/scoring_system.hpp"
#include "engine/ecs/systems/stone_throw_system.hpp"
#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/math/cinematic_camera.hpp"
#include "engine/physics/physics_world.hpp"
#include "engine/platform/input.hpp"
#include "engine/render/passes/post_process.hpp"
#include "engine/render/scene_renderer.hpp"
#include "engine/render/shadow_system.hpp"
#include "engine/render/sky_renderer.hpp"
#include "engine/render/vfx/particle_system.hpp"
#include "engine/ui/hud_renderer.hpp"
#include "engine/world/stone_level.hpp"

#include <memory>
#include <string>

namespace game::stone_siege {

class StoneSiegeGame final : public engine::core::Application {
public:
    using Application::Application;

protected:
    void onInit() override;
    void onUpdate(float dt) override;
    void onRender() override;
    void onShutdown() override;

private:
    void onWindowEvent(const engine::platform::WindowEvent& event) override;
    void loadLevel(int index);
    void restartLevel();
    void nextLevel();

    engine::ecs::World m_world;
    engine::physics::PhysicsWorld m_physics;
    engine::math::Camera m_camera;
    engine::math::CinematicCamera m_cinematic;
    engine::platform::InputMap m_input;
    StoneSceneContext m_scene;

    engine::ecs::systems::StoneCharacterSystem* m_characterSystem = nullptr;
    engine::ecs::systems::StoneThrowSystem* m_throwSystem = nullptr;
    engine::ecs::systems::ScoringSystem* m_scoringSystem = nullptr;

    std::unique_ptr<engine::render::SceneRenderer> m_sceneRenderer;
    std::unique_ptr<engine::render::SkyRenderer> m_sky;
    std::unique_ptr<engine::render::ShadowSystem> m_shadows;
    std::unique_ptr<engine::render::passes::PostProcessChain> m_post;
    std::unique_ptr<engine::render::vfx::ParticleSystem> m_particles;
    engine::audio::AudioSystem m_audio;
    engine::ui::HudRenderer m_hud;

    engine::world::StoneLevel m_currentLevel;
    float m_sceneTime = 0.0f;
    int m_frameWidth = 0;
    int m_frameHeight = 0;
    std::string m_hdriPath;
    bool m_victoryPanPlayed = false;
};

} // namespace game::stone_siege
