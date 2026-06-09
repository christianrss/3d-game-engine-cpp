#include "moon_game.hpp"

#include "engine/core/log.hpp"
#include "engine/ecs/systems/character_system.hpp"
#include "engine/ecs/systems/orbital_system.hpp"
#include "engine/ecs/systems/projectile_system.hpp"
#include "engine/ecs/systems/vehicle_system.hpp"
#include "engine/ecs/systems/weapon_system.hpp"
#include "engine/render/rhi/types.hpp"

#include <glm/gtc/matrix_transform.hpp>

namespace game::moon {

void MoonGame::onInit() {
    engine::core::Log::info("Moon Ops — vertical slice iniciando");

    setupMoonScene(m_world, m_physics, m_camera, m_scene);

    m_world.addSystem(std::make_unique<engine::ecs::systems::OrbitalSystem>());
    m_world.addSystem(std::make_unique<engine::ecs::systems::CharacterSystem>(
        m_input, m_physics, m_camera, m_scene.playerBody));
    m_world.addSystem(std::make_unique<engine::ecs::systems::VehicleSystem>(m_input, m_physics));
    m_world.addSystem(std::make_unique<engine::ecs::systems::WeaponSystem>(m_input));
    m_world.addSystem(std::make_unique<engine::ecs::systems::ProjectileSystem>(m_physics));

    m_meshRenderer = std::make_unique<engine::render::MeshRenderer>(device());
    m_deferred = std::make_unique<engine::render::passes::DeferredRenderer>(
        device(), window().width(), window().height());
    m_deferred->applyIbl("assets/hdri/space_moon.hdr");
    m_post = std::make_unique<engine::render::passes::PostProcessChain>(device());
    m_rayTracing = std::make_unique<engine::render::rt::RayTracingPass>(device());
    m_particles = std::make_unique<engine::render::vfx::ParticleSystem>(device());
    m_fog = std::make_unique<engine::render::vfx::VolumetricFog>(
        device(), window().width(), window().height());

    m_audio.init();
    m_hud.init(window().sdlWindow());

    window().setRelativeMouseMode(true);
    window().setMouseCapture(true);

    engine::core::Log::info("Backend: {} | WASD mover | F atirar | E interagir | M mapa",
                            device().backendName());
}

void MoonGame::onWindowEvent(const engine::platform::WindowEvent& event) {
    using engine::platform::WindowEventType;
    if (event.type == WindowEventType::KeyDown) {
        m_input.onKeyDown(event.keyCode);
    }
    if (event.type == WindowEventType::KeyUp) {
        m_input.onKeyUp(event.keyCode);
    }
    if (event.type == WindowEventType::MouseMotion) {
        m_input.addMouseDelta(event.mouseDeltaX, event.mouseDeltaY);
    }
}

void MoonGame::onUpdate(float dt) {
    m_sceneTime += dt;

    if (m_input.wasActionPressed(engine::platform::Action::ToggleMap)) {
        m_showMap = !m_showMap;
    }

    m_physics.step(dt);
    m_world.update(dt);
    m_animator.update(m_world, dt);
    m_particles->update(dt);

    if (auto* hud = m_world.getComponent<engine::ecs::HudStateComponent>(m_scene.player)) {
        hud->altitude = m_camera.position.y;
    }

    if (auto* vehicle = m_world.getComponent<engine::ecs::VehicleComponent>(m_scene.lander)) {
        if (vehicle->occupied && vehicle->thrust > 0.0f) {
            const auto* transform = m_world.getComponent<engine::ecs::TransformComponent>(m_scene.lander);
            if (transform) {
                m_particles->emit(engine::render::vfx::ParticleType::RocketExhaust,
                                  transform->world.position, {0.0f, -1.0f, 0.0f}, 8);
                m_audio.playEvent3D("rocket_exhaust", transform->world.position.x,
                                    transform->world.position.y, transform->world.position.z);
            }
        }
    }

    m_audio.setListener(m_camera.position.x, m_camera.position.y, m_camera.position.z,
                        m_camera.forward().x, m_camera.forward().y, m_camera.forward().z);

    m_input.endFrame();
}

void MoonGame::onRender() {
    using namespace engine::render::rhi;

    const float aspect = static_cast<float>(window().width()) / static_cast<float>(window().height());
    const ClearColor clear = backendIdentityColor(device().backend());
    const engine::math::Mat4 viewProj = m_camera.viewProjection(aspect);
    const engine::math::Mat4 model = glm::rotate(engine::math::Mat4(1.0f), m_sceneTime, engine::math::Vec3(0, 1, 0));

    device().beginFrame();

    engine::render::rhi::Viewport viewport{
        0.0f, 0.0f,
        static_cast<float>(window().width()),
        static_cast<float>(window().height()),
    };
    auto& cmd = device().commandBuffer();
    cmd.setViewport(viewport);

    if (device().backend() == engine::render::rhi::BackendType::OpenGL) {
        engine::render::rhi::ClearDepth depth{};
        cmd.beginRenderPass(clear, &depth);
        m_meshRenderer->draw(viewProj, model, m_camera.position, m_sceneTime);
        cmd.endRenderPass();
    } else {
        device().clear(clear);
    }

    m_deferred->lightingPass(glm::inverse(viewProj), {
        .direction = {0.4f, 0.8f, 0.2f},
        .color = {3.0f, 3.0f, 2.8f},
    });

    m_fog->render(glm::inverse(viewProj));
    m_particles->render();
    m_rayTracing->render();
    m_post->apply({.bloomIntensity = 0.35f, .exposure = 1.1f});

    m_hud.beginFrame(window().width(), window().height());
    m_hud.draw(m_world, m_camera, m_showMap);
    m_hud.endFrame();

    device().present();
    device().endFrame();
}

void MoonGame::onShutdown() {
    m_hud.shutdown();
    m_audio.shutdown();
    engine::core::Log::info("Moon Ops encerrado");
}

} // namespace game::moon
