#pragma once

#include "scene_setup.hpp"

#include "engine/core/application.hpp"
#include "engine/ecs/systems/urban_character_system.hpp"
#include "engine/ecs/systems/urban_vehicle_system.hpp"
#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"
#include "engine/physics/physics_world.hpp"
#include "engine/platform/input.hpp"
#include "engine/render/passes/post_process.hpp"
#include "engine/render/scene_renderer.hpp"
#include "engine/render/shadow_system.hpp"
#include "engine/render/sky_renderer.hpp"
#include "engine/ui/hud_renderer.hpp"
#include "engine/world/time_of_day.hpp"
#include "engine/world/world_streaming.hpp"

#include <memory>

namespace game::urban {

class UrbanGame final : public engine::core::Application {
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
    UrbanSceneContext m_scene;
    engine::world::TimeOfDayState m_timeOfDay;
    std::unique_ptr<engine::world::WorldStreaming> m_streaming;

    engine::ecs::systems::UrbanCharacterSystem* m_characterSystem = nullptr;
    engine::ecs::systems::UrbanVehicleSystem* m_vehicleSystem = nullptr;
    std::unique_ptr<engine::render::SceneRenderer> m_sceneRenderer;
    std::unique_ptr<engine::render::SkyRenderer> m_sky;
    std::unique_ptr<engine::render::ShadowSystem> m_shadows;
    std::unique_ptr<engine::render::passes::PostProcessChain> m_post;
    engine::ui::HudRenderer m_hud;

    float m_sceneTime = 0.0f;
    int m_frameWidth = 0;
    int m_frameHeight = 0;
};

} // namespace game::urban
