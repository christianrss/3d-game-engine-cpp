#include "hud_renderer.hpp"

#include "engine/core/log.hpp"
#include "engine/ecs/components.hpp"
#include "engine/math/types.hpp"

#include <glm/glm.hpp>
#include <imgui.h>
#include <SDL3/SDL.h>

#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl3.h"

#include <cmath>

#if ENGINE_BACKEND_OPENGL
#include <glad/glad.h>
#endif

namespace engine::ui {

bool HudRenderer::init(SDL_Window* window) {
    if (!window) return false;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    m_window = window;
    if (!ImGui_ImplSDL3_InitForOpenGL(window, SDL_GL_GetCurrentContext())) {
        core::Log::error("Falha ao inicializar ImGui SDL3");
        return false;
    }
    if (!ImGui_ImplOpenGL3_Init("#version 460 core")) {
        core::Log::error("Falha ao inicializar ImGui OpenGL3");
        ImGui_ImplSDL3_Shutdown();
        return false;
    }

    m_initialized = true;
    core::Log::info("HUD ImGui inicializado (SDL3 + OpenGL3)");
    return true;
}

void HudRenderer::shutdown() {
    if (!m_initialized) return;
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    m_initialized = false;
    m_window = nullptr;
}

void HudRenderer::beginFrame(int displayWidth, int displayHeight) {
    if (!m_initialized) return;
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(displayWidth), static_cast<float>(displayHeight));
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

void HudRenderer::draw(const ecs::World& world, const math::Camera& camera, bool showMap) {
    if (!m_initialized) return;

    const auto& hudStates = world.components<ecs::HudStateComponent>();
    const auto& weapons = world.components<ecs::WeaponComponent>();
    const auto& transforms = world.components<ecs::TransformComponent>();
    const auto& enemies = world.components<ecs::EnemyTag>();

    float health = 100.0f;
    float maxHealth = 100.0f;
    float shield = 100.0f;
    float maxShield = 100.0f;
    float oxygen = 100.0f;
    float altitude = camera.position.y;
    float hitFlash = 0.0f;
    float damageFlash = 0.0f;
    int ammo = 0;

    if (!hudStates.data().empty()) {
        const auto& hud = hudStates.data().front();
        health = hud.health;
        maxHealth = hud.maxHealth;
        shield = hud.shield;
        maxShield = hud.maxShield;
        oxygen = hud.oxygen;
        altitude = hud.altitude;
        hitFlash = hud.hitMarkerFlash;
        damageFlash = hud.damageFlash;
    }
    if (!weapons.data().empty()) {
        ammo = weapons.data().front().ammo;
    }

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const ImVec2 center(screen.x * 0.5f, screen.y * 0.5f);

    if (damageFlash > 0.0f) {
        const int alpha = static_cast<int>(80.0f * (damageFlash / 0.35f));
        dl->AddRectFilled(ImVec2(0, 0), screen, IM_COL32(180, 40, 40, alpha));
    }

    const ImU32 crossColor = hitFlash > 0.0f ? IM_COL32(80, 220, 255, 255) : IM_COL32(220, 240, 255, 200);
    const float gap = 6.0f;
    const float arm = 14.0f;
    dl->AddLine(ImVec2(center.x - arm - gap, center.y), ImVec2(center.x - gap, center.y), crossColor, 2.0f);
    dl->AddLine(ImVec2(center.x + gap, center.y), ImVec2(center.x + arm + gap, center.y), crossColor, 2.0f);
    dl->AddLine(ImVec2(center.x, center.y - arm - gap), ImVec2(center.x, center.y - gap), crossColor, 2.0f);
    dl->AddLine(ImVec2(center.x, center.y + gap), ImVec2(center.x, center.y + arm + gap), crossColor, 2.0f);
    dl->AddCircle(center, 18.0f, IM_COL32(80, 200, 255, 80), 32, 1.5f);

    const ImVec2 shieldCenter(screen.x * 0.5f, screen.y - 72.0f);
    const float shieldRadius = 52.0f;
    const float shieldStart = 3.14159265f * 0.75f;
    const float shieldEnd = 3.14159265f * 2.25f;
    dl->PathArcTo(shieldCenter, shieldRadius, shieldStart, shieldEnd, 48);
    dl->PathStroke(IM_COL32(40, 80, 120, 120), 0, 6.0f);
    const float shieldFrac = maxShield > 0.0f ? shield / maxShield : 0.0f;
    dl->PathArcTo(shieldCenter, shieldRadius, shieldStart,
                  shieldStart + (shieldEnd - shieldStart) * shieldFrac, 48);
    dl->PathStroke(IM_COL32(60, 180, 255, 230), 0, 6.0f);

    const ImVec2 healthPos(24.0f, screen.y - 48.0f);
    const float healthW = 180.0f;
    dl->AddRectFilled(healthPos, ImVec2(healthPos.x + healthW, healthPos.y + 14.0f), IM_COL32(30, 30, 40, 180), 4.0f);
    const float healthFrac = maxHealth > 0.0f ? health / maxHealth : 0.0f;
    dl->AddRectFilled(healthPos, ImVec2(healthPos.x + healthW * healthFrac, healthPos.y + 14.0f),
                      IM_COL32(60, 200, 90, 220), 4.0f);
    dl->AddText(ImVec2(healthPos.x, healthPos.y - 18.0f), IM_COL32(200, 220, 230, 220), "VITAL");

    char ammoText[32];
    std::snprintf(ammoText, sizeof(ammoText), "LASER  %d", ammo);
    const ImVec2 ammoSize = ImGui::CalcTextSize(ammoText);
    dl->AddText(ImVec2(screen.x - ammoSize.x - 28.0f, screen.y - 42.0f), IM_COL32(80, 220, 255, 240), ammoText);

    char altText[48];
    std::snprintf(altText, sizeof(altText), "ALT %.0fm  O2 %.0f%%", altitude, oxygen);
    dl->AddText(ImVec2(24.0f, 18.0f), IM_COL32(180, 190, 200, 200), altText);

    int enemyCount = 0;
    for (const ecs::EntityId id : enemies.entities()) {
        (void)id;
        ++enemyCount;
    }
    char objText[64];
    std::snprintf(objText, sizeof(objText), "HOSTIS: %d  |  MOUSE1 ATIRAR", enemyCount);
    dl->AddText(ImVec2(screen.x * 0.5f - 90.0f, 18.0f), IM_COL32(255, 120, 100, 220), objText);

    for (const ecs::EntityId id : enemies.entities()) {
        const auto* transform = transforms.get(id);
        if (!transform) continue;
        const math::Vec3 toEnemy = transform->world.position - camera.position;
        const float dist = glm::length(toEnemy);
        if (dist < 8.0f || dist > 80.0f) continue;
        const math::Vec3 dir = math::normalize(toEnemy);
        const math::Vec3 forward = camera.forward();
        const math::Vec3 right = camera.right();
        const float dotF = glm::dot(dir, forward);
        if (dotF < 0.55f) continue;
        const float dotR = glm::dot(dir, right);
        const ImVec2 marker(center.x + dotR * 120.0f, center.y - dotF * 80.0f);
        dl->AddCircle(marker, 5.0f, IM_COL32(255, 90, 70, 140), 12, 1.5f);
    }

    if (showMap) {
        ImGui::SetNextWindowPos(ImVec2(screen.x - 240, 50), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(220, 220), ImGuiCond_Always);
        if (ImGui::Begin("Mapa Tático", nullptr, ImGuiWindowFlags_NoResize)) {
            ImGui::Text("Mare Tranquillitatis");
            const ImVec2 mapOrigin = ImGui::GetCursorScreenPos();
            const float mapSize = 180.0f;
            ImDrawList* mapDl = ImGui::GetWindowDrawList();
            mapDl->AddRectFilled(mapOrigin, ImVec2(mapOrigin.x + mapSize, mapOrigin.y + mapSize),
                                 IM_COL32(30, 32, 40, 220), 4.0f);
            const auto plot = [&](float wx, float wz, ImU32 color, float r) {
                const float mx = mapOrigin.x + mapSize * 0.5f + wx * 0.35f;
                const float mz = mapOrigin.y + mapSize * 0.5f + wz * 0.35f;
                mapDl->AddCircleFilled(ImVec2(mx, mz), r, color);
            };
            plot(camera.position.x, camera.position.z, IM_COL32(80, 200, 255, 255), 4.0f);
            for (const ecs::EntityId id : enemies.entities()) {
                const auto* t = transforms.get(id);
                if (t) plot(t->world.position.x, t->world.position.z, IM_COL32(255, 80, 60, 255), 3.0f);
            }
            plot(18.0f, -4.0f, IM_COL32(200, 200, 220, 255), 5.0f);
            ImGui::Dummy(ImVec2(mapSize, mapSize));
        }
        ImGui::End();
    }
}

void HudRenderer::endFrame() {
    if (!m_initialized) return;
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
#if ENGINE_BACKEND_OPENGL
    glDisable(GL_SCISSOR_TEST);
#endif
}

} // namespace engine::ui
