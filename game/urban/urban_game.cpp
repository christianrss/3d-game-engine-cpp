#include "urban_game.hpp"

#include "engine/ai/pedestrian_system.hpp"
#include "engine/ai/traffic_system.hpp"
#include "engine/assets/texture_loader.hpp"
#include "engine/core/log.hpp"
#include "engine/ecs/components.hpp"
#include "engine/platform/window.hpp"
#include "engine/render/rhi/types.hpp"

#include <imgui.h>

#if ENGINE_BACKEND_OPENGL
#include <glad/glad.h>
#endif

namespace game::urban {

void UrbanGame::onInit() {
    engine::core::Log::info("Urban Slice — vertical slice iniciando");

    const auto layout = engine::world::loadCityLayout("assets/urban/map/city_layout.json");
    m_streaming = std::make_unique<engine::world::WorldStreaming>(layout);
    setupUrbanScene(m_world, m_physics, m_camera, layout, m_scene);

    auto characterSystem = std::make_unique<engine::ecs::systems::UrbanCharacterSystem>(
        m_input, m_physics, m_camera, m_scene.playerBody);
    m_characterSystem = characterSystem.get();
    m_world.addSystem(std::move(characterSystem));

    auto vehicleSystem = std::make_unique<engine::ecs::systems::UrbanVehicleSystem>(
        m_input, m_physics, m_camera, m_scene.playerBody, m_scene.player, m_scene.playerVehicle);
    m_vehicleSystem = vehicleSystem.get();
    m_world.addSystem(std::move(vehicleSystem));

    m_world.addSystem(std::make_unique<engine::ai::TrafficSystem>(m_physics));
    m_world.addSystem(std::make_unique<engine::ai::PedestrianSystem>());

    m_sceneRenderer = std::make_unique<engine::render::SceneRenderer>(device());
    m_sky = std::make_unique<engine::render::SkyRenderer>(device());
    m_sky->setStyle(engine::render::SkyStyle::Urban);
    m_shadows = std::make_unique<engine::render::ShadowSystem>(device());

    window().drawableSize(m_frameWidth, m_frameHeight);
    if (m_frameWidth < 1) m_frameWidth = window().width();
    if (m_frameHeight < 1) m_frameHeight = window().height();

    m_post = std::make_unique<engine::render::passes::PostProcessChain>(device(), m_frameWidth, m_frameHeight);

    m_timeOfDay = engine::world::TimeOfDaySystem::evaluate(8.0f);
    m_hud.init(window().sdlWindow());

    window().setRelativeMouseMode(true);
    window().setMouseCapture(true);

    engine::core::Log::info("Urban Slice | WASD mover/dirigir | E entrar/sair carro | Shift sprint");
}

void UrbanGame::onWindowEvent(const engine::platform::WindowEvent& event) {
    using engine::platform::WindowEventType;
    if (event.type == WindowEventType::KeyDown) m_input.onKeyDown(event.keyCode);
    if (event.type == WindowEventType::KeyUp) m_input.onKeyUp(event.keyCode);
    if (event.type == WindowEventType::MouseMotion) m_input.addMouseDelta(event.mouseDeltaX, event.mouseDeltaY);
    if (event.type == WindowEventType::MouseButtonDown) m_input.onMouseDown(event.mouseButton);
    if (event.type == WindowEventType::MouseButtonUp) m_input.onMouseUp(event.mouseButton);
}

void UrbanGame::onUpdate(float dt) {
    m_sceneTime += dt;
    engine::world::TimeOfDaySystem tod;
    tod.advance(m_timeOfDay, dt);

    if (auto* hud = m_world.getComponent<engine::ecs::UrbanHudComponent>(m_scene.player)) {
        hud->timeOfDayHours = m_timeOfDay.hours;
    }

    m_world.update(dt);
    m_physics.step(dt);
    m_characterSystem->syncFromPhysics(m_world);
    m_vehicleSystem->syncCamera(m_world);

    m_sky->setAtmosphere(m_timeOfDay.sunDirection, m_timeOfDay.blendNight);
    m_sceneRenderer->setLighting(m_timeOfDay.sunDirection, m_timeOfDay.sunColor, m_timeOfDay.sunIntensity,
                                 m_timeOfDay.ambientColor, m_timeOfDay.exposure, 0.0018f);
    m_input.endFrame();
}

void UrbanGame::onRender() {
    using namespace engine::render::rhi;

    int frameW = 0;
    int frameH = 0;
    window().drawableSize(frameW, frameH);
    if (frameW < 1) frameW = window().width();
    if (frameH < 1) frameH = window().height();

    if (m_frameWidth != frameW || m_frameHeight != frameH) {
        m_frameWidth = frameW;
        m_frameHeight = frameH;
        device().resize(frameW, frameH);
        m_post->resize(frameW, frameH);
    }

    const float aspect = static_cast<float>(frameW) / static_cast<float>(frameH);
    const ClearColor sky{0.55f, 0.68f, 0.82f, 1.0f};
    const engine::math::Mat4 viewProj = m_camera.viewProjection(aspect);

    device().beginFrame();
#if ENGINE_BACKEND_OPENGL
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
#endif

    engine::render::rhi::Viewport viewport{
        0.0f, 0.0f, static_cast<float>(frameW), static_cast<float>(frameH),
    };
    device().commandBuffer().setViewport(viewport);

    engine::math::Vec3 shadowFocus = m_camera.position;
    if (auto* t = m_world.getComponent<engine::ecs::TransformComponent>(m_scene.player)) {
        shadowFocus = t->world.position;
    }
    m_shadows->update(m_camera, m_timeOfDay.sunDirection, shadowFocus);
    m_shadows->renderShadowMaps(*m_sceneRenderer, m_world, m_sceneTime);
    m_post->beginScene(sky);
    m_sky->draw(m_camera, viewProj, m_sceneTime);
    m_shadows->bindForForwardPass();
    m_sceneRenderer->drawWorld(m_world, viewProj, m_camera, m_sceneTime);
    m_post->endScene();
    m_post->apply({.bloomIntensity = 0.12f, .exposure = m_timeOfDay.exposure});

#if ENGINE_BACKEND_OPENGL
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
#endif

    m_hud.beginFrame(frameW, frameH);
    if (auto* hud = m_world.getComponent<engine::ecs::UrbanHudComponent>(m_scene.player)) {
        ImGui::SetNextWindowPos({12.0f, 12.0f});
        ImGui::SetNextWindowBgAlpha(0.55f);
        if (ImGui::Begin("Urban HUD", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize)) {
            const int hours = static_cast<int>(hud->timeOfDayHours);
            const int minutes = static_cast<int>((hud->timeOfDayHours - static_cast<float>(hours)) * 60.0f);
            ImGui::Text("Hora: %02d:%02d", hours, minutes);
            if (hud->inVehicle) {
                ImGui::Text("Velocidade: %.0f km/h", hud->vehicleSpeed * 3.6f);
            }
            if (!hud->interactHint.empty()) {
                ImGui::Text("%s", hud->interactHint.c_str());
            }
            ImGui::Text("WASD | E carro | Shift sprint");
        }
        ImGui::End();
    }
    m_hud.endFrame();

    device().present();
    device().endFrame();
}

void UrbanGame::onShutdown() {
    m_hud.shutdown();
    engine::core::Log::info("Urban Slice encerrado");
}

} // namespace game::urban
