#include "moon_game.hpp"



#include "engine/core/log.hpp"

#include "engine/ecs/systems/drone_system.hpp"

#include "engine/ecs/systems/orbital_system.hpp"

#include "engine/ecs/systems/projectile_system.hpp"

#include "engine/ecs/systems/vehicle_system.hpp"

#include "engine/ecs/systems/weapon_system.hpp"

#include "engine/assets/texture_loader.hpp"

#include "engine/render/rhi/types.hpp"

#include "engine/render/scene_renderer.hpp"



#include <algorithm>

#include <glm/gtc/matrix_transform.hpp>

#if ENGINE_BACKEND_OPENGL
#include <glad/glad.h>
#endif



namespace game::moon {



void MoonGame::onInit() {

    engine::core::Log::info("Moon Ops — vertical slice iniciando");



    setupMoonScene(m_world, m_physics, m_camera, m_scene);



    m_audio.init();

    m_particles = std::make_unique<engine::render::vfx::ParticleSystem>(device());



    m_world.addSystem(std::make_unique<engine::ecs::systems::OrbitalSystem>());

    auto characterSystem = std::make_unique<engine::ecs::systems::CharacterSystem>(

        m_input, m_physics, m_camera, m_scene.playerBody, m_audio, *m_particles);

    m_characterSystem = characterSystem.get();

    m_world.addSystem(std::move(characterSystem));

    m_world.addSystem(std::make_unique<engine::ecs::systems::VehicleSystem>(m_input, m_physics));

    m_world.addSystem(std::make_unique<engine::ecs::systems::WeaponSystem>(

        m_input, m_camera, *m_particles, m_audio));

    m_world.addSystem(std::make_unique<engine::ecs::systems::DroneSystem>(

        m_scene.player, *m_particles, m_audio));

    m_world.addSystem(std::make_unique<engine::ecs::systems::ProjectileSystem>(

        m_physics, *m_particles, m_audio, &m_lua));



    m_sceneRenderer = std::make_unique<engine::render::SceneRenderer>(device());

    m_sky = std::make_unique<engine::render::SkyRenderer>(device());

    m_sky->loadHdrSky("assets/hdri/space_night.hdr");

    m_shadows = std::make_unique<engine::render::ShadowSystem>(device());

    window().drawableSize(m_frameWidth, m_frameHeight);
    if (m_frameWidth < 1) m_frameWidth = window().width();
    if (m_frameHeight < 1) m_frameHeight = window().height();

    m_deferred = std::make_unique<engine::render::passes::DeferredRenderer>(
        device(), m_frameWidth, m_frameHeight);

    m_deferred->applyIbl("assets/hdri/space_night.hdr");

    const auto iblAmbient = engine::assets::loadHdrAmbientColor("assets/hdri/space_night.hdr");

    m_sceneRenderer->setLighting({0.35f, 0.72f, 0.22f}, {5.0f, 4.8f, 4.2f}, 4.0f, iblAmbient * 1.8f, 1.0f);

    m_post = std::make_unique<engine::render::passes::PostProcessChain>(
        device(), m_frameWidth, m_frameHeight);

    m_rayTracing = std::make_unique<engine::render::rt::RayTracingPass>(device());

    m_fog = std::make_unique<engine::render::vfx::VolumetricFog>(
        device(), m_frameWidth, m_frameHeight);

    m_hud.init(window().sdlWindow());



    if (m_lua.loadScript("scripts/main.lua")) {

        m_lua.callOnInit();

    }



    window().setRelativeMouseMode(true);

    window().setMouseCapture(true);



    engine::core::Log::info("Backend: {} | WASD mover | Mouse1 laser | R recarregar | E lander | M mapa",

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

    if (event.type == WindowEventType::MouseButtonDown) {

        m_input.onMouseDown(event.mouseButton);

    }

    if (event.type == WindowEventType::MouseButtonUp) {

        m_input.onMouseUp(event.mouseButton);

    }

}



void MoonGame::onUpdate(float dt) {

    m_sceneTime += dt;



    if (m_input.wasActionPressed(engine::platform::Action::ToggleMap)) {

        m_showMap = !m_showMap;

    }



    m_world.update(dt);

    m_physics.step(dt);

    m_characterSystem->syncFromPhysics(m_world);



    m_lua.callOnUpdate(dt);

    m_animator.update(m_world, dt);

    m_particles->update(dt);



    if (auto* hud = m_world.getComponent<engine::ecs::HudStateComponent>(m_scene.player)) {

        hud->altitude = m_camera.position.y;

        hud->oxygen = std::max(0.0f, hud->oxygen - dt * 0.02f);

        hud->hitMarkerFlash = std::max(0.0f, hud->hitMarkerFlash - dt);

        hud->damageFlash = std::max(0.0f, hud->damageFlash - dt);

        if (hud->shieldRegenDelay > 0.0f) {

            hud->shieldRegenDelay -= dt;

        } else if (hud->shield < hud->maxShield) {

            hud->shield = std::min(hud->maxShield, hud->shield + dt * 18.0f);

        }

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
        m_deferred->resize(frameW, frameH);
        m_fog = std::make_unique<engine::render::vfx::VolumetricFog>(device(), frameW, frameH);
    }

    const float aspect = static_cast<float>(frameW) / static_cast<float>(frameH);

    const ClearColor sky{0.02f, 0.02f, 0.06f, 1.0f};

    const engine::math::Mat4 viewProj = m_camera.viewProjection(aspect);



    device().beginFrame();

#if ENGINE_BACKEND_OPENGL
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
#endif

    engine::render::rhi::Viewport viewport{

        0.0f, 0.0f,

        static_cast<float>(frameW),

        static_cast<float>(frameH),

    };

    auto& cmd = device().commandBuffer();

    cmd.setViewport(viewport);



    const engine::math::Vec3 sunDir{0.4f, 0.8f, 0.2f};

    engine::math::Vec3 shadowFocus = m_camera.position;

    if (auto* playerTransform = m_world.getComponent<engine::ecs::TransformComponent>(m_scene.player)) {

        shadowFocus = playerTransform->world.position;

    }

    m_shadows->update(m_camera, sunDir, shadowFocus);

    m_shadows->renderShadowMaps(*m_sceneRenderer, m_world, m_sceneTime);



    m_post->beginScene(sky);

    m_sky->draw(m_camera, viewProj, m_sceneTime);

    m_shadows->bindForForwardPass();

    m_sceneRenderer->drawWorld(m_world, viewProj, m_camera, m_sceneTime,

                               engine::render::SceneRenderPass::Forward);

    m_sceneRenderer->drawLasers(m_world, viewProj, m_camera, m_sceneTime);

    m_sceneRenderer->drawViewModel(m_world, m_scene.player, viewProj, m_camera, m_sceneTime);

    m_particles->render(viewProj, m_camera.position);

    m_post->endScene();



    m_fog->render(glm::inverse(viewProj));

    m_rayTracing->render();

    m_post->apply({.bloomIntensity = 0.9f, .exposure = 1.45f});



    m_hud.beginFrame(frameW, frameH);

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

