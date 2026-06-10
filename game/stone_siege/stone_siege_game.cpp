#include "stone_siege_game.hpp"

#include "engine/audio/audio_system.hpp"
#include "engine/core/log.hpp"
#include "engine/ecs/components.hpp"
#include "engine/platform/window.hpp"
#include "engine/render/rhi/types.hpp"

#include <algorithm>
#include <imgui.h>

#if ENGINE_BACKEND_OPENGL
#include <glad/glad.h>
#endif

namespace game::stone_siege {

namespace {

bool worldToScreen(const engine::math::Vec3& world, const engine::math::Mat4& viewProj, ImVec2 display,
                   ImVec2& out) {
    const glm::vec4 clip = viewProj * glm::vec4(world, 1.0f);
    if (clip.w <= 0.001f) return false;
    const glm::vec3 ndc = glm::vec3(clip) / clip.w;
    out.x = (ndc.x * 0.5f + 0.5f) * display.x;
    out.y = (-ndc.y * 0.5f + 0.5f) * display.y;
    return ndc.z >= -1.0f && ndc.z <= 1.0f;
}

} // namespace

void StoneSiegeGame::onInit() {
    engine::core::Log::info("Stone Siege — iniciando");

    m_audio.init();
    m_particles = std::make_unique<engine::render::vfx::ParticleSystem>(device());
    m_sceneRenderer = std::make_unique<engine::render::SceneRenderer>(device());
    m_sky = std::make_unique<engine::render::SkyRenderer>(device());
    m_shadows = std::make_unique<engine::render::ShadowSystem>(device());

    window().drawableSize(m_frameWidth, m_frameHeight);
    if (m_frameWidth < 1) m_frameWidth = window().width();
    if (m_frameHeight < 1) m_frameHeight = window().height();
    m_post = std::make_unique<engine::render::passes::PostProcessChain>(device(), m_frameWidth, m_frameHeight);

    m_hud.init(window().sdlWindow());
    window().setRelativeMouseMode(true);
    window().setMouseCapture(true);

    loadLevel(0);

    engine::core::Log::info("Stone Siege | LMB arremessar | 1-5 pedras | R reiniciar | N próximo");
}

void StoneSiegeGame::loadLevel(int index) {
    m_physics.clear();
    m_world = engine::ecs::World{};
    m_scene = {};
    m_characterSystem = nullptr;
    m_throwSystem = nullptr;
    m_scoringSystem = nullptr;

    m_scene.levelIndex = index;
    const std::string path = levelPathForIndex(index);
    m_currentLevel = engine::world::loadStoneLevel(path);
    m_hdriPath = m_currentLevel.hdri;
    setupStoneLevel(m_world, m_physics, m_camera, m_currentLevel, m_scene);

    auto characterSystem = std::make_unique<engine::ecs::systems::StoneCharacterSystem>(
        m_input, m_physics, m_camera, m_scene.playerBody, m_audio, *m_particles, 0.0f);
    m_characterSystem = characterSystem.get();
    m_world.addSystem(std::move(characterSystem));

    m_world.addSystem(std::make_unique<engine::ecs::systems::PhysicsSyncSystem>(m_physics));

    auto throwSystem = std::make_unique<engine::ecs::systems::StoneThrowSystem>(
        m_input, m_physics, m_camera, m_cinematic, m_audio, *m_particles, m_scene.player);
    m_throwSystem = throwSystem.get();
    m_world.addSystem(std::move(throwSystem));

    auto destructionSystem = std::make_unique<engine::ecs::systems::DestructionSystem>(
        m_physics, m_cinematic, m_audio, *m_particles, *m_throwSystem);
    m_world.addSystem(std::move(destructionSystem));

    auto scoringSystem = std::make_unique<engine::ecs::systems::ScoringSystem>(m_scene.player);
    m_scoringSystem = scoringSystem.get();
    m_scoringSystem->setLevelIndex(index);
    m_world.addSystem(std::move(scoringSystem));

    m_cinematic.setMode(engine::math::CinematicMode::FPS);
    m_sceneTime = 0.0f;
    m_victoryPanPlayed = false;
}

void StoneSiegeGame::restartLevel() {
    loadLevel(m_scene.levelIndex);
}

void StoneSiegeGame::nextLevel() {
    const int next = std::min(m_scene.levelIndex + 1, 4);
    loadLevel(next);
}

void StoneSiegeGame::onWindowEvent(const engine::platform::WindowEvent& event) {
    using engine::platform::WindowEventType;
    if (event.type == WindowEventType::KeyDown) m_input.onKeyDown(event.keyCode);
    if (event.type == WindowEventType::KeyUp) m_input.onKeyUp(event.keyCode);
    if (event.type == WindowEventType::MouseMotion) m_input.addMouseDelta(event.mouseDeltaX, event.mouseDeltaY);
    if (event.type == WindowEventType::MouseButtonDown) m_input.onMouseDown(event.mouseButton);
    if (event.type == WindowEventType::MouseButtonUp) m_input.onMouseUp(event.mouseButton);
    if (event.type == WindowEventType::MouseWheel) m_input.addScrollDelta(event.scrollY);
}

void StoneSiegeGame::onUpdate(float dt) {
    if (m_input.wasActionPressed(engine::platform::Action::SkipCinematic) && m_cinematic.isActive()) {
        m_cinematic.skip();
    }
    if (m_input.wasActionPressed(engine::platform::Action::RestartLevel)) {
        restartLevel();
        m_input.endFrame();
        return;
    }
    if (m_input.wasActionPressed(engine::platform::Action::NextLevel)) {
        if (auto* score = m_world.getComponent<engine::ecs::StoneScoreComponent>(m_scene.scoreEntity)) {
            if (score->levelComplete) nextLevel();
        }
    }

    const float timeScale = m_cinematic.desiredTimeScale();
    const float scaledDt = dt * timeScale;

    m_sceneTime += scaledDt;

    engine::math::Vec3 followTarget = m_camera.position + m_camera.forward() * 5.0f;
    if (m_throwSystem && m_throwSystem->hasActiveStone()) {
        if (auto* t = m_world.getComponent<engine::ecs::TransformComponent>(
                m_throwSystem->activeStoneEntity())) {
            followTarget = t->world.position;
        }
    }

    if (!m_cinematic.isActive()) {
        m_world.update(scaledDt);
        m_physics.step(scaledDt);
        m_characterSystem->syncFromPhysics(m_world);
    } else {
        m_physics.step(scaledDt);
        m_world.update(scaledDt);
    }

    m_cinematic.update(scaledDt, m_camera, followTarget);
    if (m_cinematic.isActive()) {
        m_cinematic.applyTo(m_camera);
    }

    m_particles->update(scaledDt);

    m_audio.setListener(m_camera.position.x, m_camera.position.y, m_camera.position.z,
                        m_camera.forward().x, m_camera.forward().y, m_camera.forward().z);

    if (auto* hud = m_world.getComponent<engine::ecs::StoneHudComponent>(m_scene.player)) {
        hud->cinematicActive = m_cinematic.isActive();
        if (hud->hitMarkerFlash > 0.0f) hud->hitMarkerFlash -= scaledDt;
    }

    if (auto* score = m_world.getComponent<engine::ecs::StoneScoreComponent>(m_scene.scoreEntity)) {
        if (score->levelComplete && !m_victoryPanPlayed && !m_cinematic.isActive()) {
            engine::math::Vec3 focus{0.0f, 3.0f, 15.0f};
            if (auto* pt = m_world.getComponent<engine::ecs::TransformComponent>(m_scene.player)) {
                focus = pt->world.position + m_camera.forward() * 12.0f;
            }
            m_cinematic.beginVictoryPan(focus);
            m_victoryPanPlayed = true;
        }
    }

    m_input.endFrame();
}

void StoneSiegeGame::onRender() {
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
    const ClearColor sky{0.55f, 0.62f, 0.72f, 1.0f};
    const engine::math::Mat4 viewProj = m_camera.viewProjection(aspect);

    device().beginFrame();
#if ENGINE_BACKEND_OPENGL
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
#endif

    engine::render::rhi::Viewport viewport{0.0f, 0.0f, static_cast<float>(frameW), static_cast<float>(frameH)};
    device().commandBuffer().setViewport(viewport);

    engine::math::Vec3 shadowFocus = m_camera.position;
    if (auto* t = m_world.getComponent<engine::ecs::TransformComponent>(m_scene.player)) {
        shadowFocus = t->world.position;
    }
    m_shadows->update(m_camera, {0.3f, -0.8f, 0.2f}, shadowFocus);
    m_shadows->renderShadowMaps(*m_sceneRenderer, m_world, m_sceneTime);

    m_post->beginScene(sky);
    m_sky->draw(m_camera, viewProj, m_sceneTime);
    m_shadows->bindForForwardPass();
    m_sceneRenderer->drawWorld(m_world, viewProj, m_camera, m_sceneTime);
    m_particles->render(viewProj, m_camera.position);
    m_post->endScene();
    m_post->apply({.bloomIntensity = 0.15f, .exposure = 1.0f});

#if ENGINE_BACKEND_OPENGL
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
#endif

    m_hud.beginFrame(frameW, frameH);
    ImDrawList* overlay = ImGui::GetBackgroundDrawList();
    const ImVec2 screenSize(static_cast<float>(frameW), static_cast<float>(frameH));
    const ImVec2 crossCenter(screenSize.x * 0.5f, screenSize.y * 0.5f);

    if (auto* hud = m_world.getComponent<engine::ecs::StoneHudComponent>(m_scene.player)) {
        const float crossGap = 6.0f + hud->chargePower * 10.0f;
        const float crossArm = 12.0f + hud->chargePower * 6.0f;
        const ImU32 crossColor = IM_COL32(240, 245, 255, 220);
        overlay->AddLine({crossCenter.x - crossArm - crossGap, crossCenter.y},
                         {crossCenter.x - crossGap, crossCenter.y}, crossColor, 2.0f);
        overlay->AddLine({crossCenter.x + crossGap, crossCenter.y},
                         {crossCenter.x + crossArm + crossGap, crossCenter.y}, crossColor, 2.0f);
        overlay->AddLine({crossCenter.x, crossCenter.y - crossArm - crossGap},
                         {crossCenter.x, crossCenter.y - crossGap}, crossColor, 2.0f);
        overlay->AddLine({crossCenter.x, crossCenter.y + crossGap},
                         {crossCenter.x, crossCenter.y + crossArm + crossGap}, crossColor, 2.0f);

        if (hud->charging && m_throwSystem) {
            const auto& points = m_throwSystem->trajectoryPreview();
            ImVec2 prev{};
            bool hasPrev = false;
            for (const engine::math::Vec3& pt : points) {
                ImVec2 screen{};
                if (!worldToScreen(pt, viewProj, screenSize, screen)) {
                    hasPrev = false;
                    continue;
                }
                if (hasPrev) {
                    overlay->AddLine(prev, screen, IM_COL32(120, 220, 255, 180), 2.0f);
                }
                overlay->AddCircleFilled(screen, 2.0f, IM_COL32(180, 240, 255, 200));
                prev = screen;
                hasPrev = true;
            }
        }

        ImGui::SetNextWindowPos({12.0f, 12.0f});
        ImGui::SetNextWindowBgAlpha(0.6f);
        if (ImGui::Begin("Stone Siege HUD", nullptr,
                         ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("%s", hud->levelName.c_str());
            ImGui::Text("Score: %d", hud->score);
            ImGui::Text("Pedras: %d", hud->stonesRemaining);
            ImGui::Text("Pedra: %d", hud->selectedStone + 1);
            ImGui::Text("%s", hud->objectiveText.c_str());
            if (hud->charging) {
                ImGui::ProgressBar(hud->chargePower, ImVec2(120, 0), "Força");
            }
            if (hud->cinematicActive) {
                ImGui::Text("[Cinemática] Espaço pular");
            }
            for (int s = 0; s < hud->stars; ++s) ImGui::SameLine(), ImGui::Text("*");
        }
        ImGui::End();

        if (auto* score = m_world.getComponent<engine::ecs::StoneScoreComponent>(m_scene.scoreEntity)) {
            if (score->levelComplete || score->levelFailed) {
                ImGui::SetNextWindowPos({static_cast<float>(frameW) * 0.5f - 100.0f,
                                         static_cast<float>(frameH) * 0.4f});
                ImGui::SetNextWindowBgAlpha(0.85f);
                if (ImGui::Begin("Resultado", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                    if (score->levelComplete) {
                        ImGui::Text("Nível completo!");
                        ImGui::Text("Estrelas: %d/3", score->stars);
                        ImGui::Text("Score final: %d", score->score);
                        ImGui::Text("Pressione N para próximo nível");
                    } else {
                        ImGui::Text("Falhou! Pressione R para tentar novamente");
                    }
                }
                ImGui::End();
            }
        }
    }
    m_hud.endFrame();

    device().present();
    device().endFrame();
}

void StoneSiegeGame::onShutdown() {
    m_hud.shutdown();
    m_audio.shutdown();
    engine::core::Log::info("Stone Siege encerrado");
}

} // namespace game::stone_siege
