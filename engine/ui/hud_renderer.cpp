#include "hud_renderer.hpp"

#include "engine/core/log.hpp"

#include <imgui.h>
#include <SDL3/SDL.h>

#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl3.h"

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

    float health = 100.0f;
    float oxygen = 100.0f;
    float altitude = camera.position.y;
    int ammo = 0;

    if (!hudStates.data().empty()) {
        health = hudStates.data().front().health;
        oxygen = hudStates.data().front().oxygen;
        altitude = hudStates.data().front().altitude;
    }
    if (!weapons.data().empty()) {
        ammo = weapons.data().front().ammo;
    }

    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.4f);
    if (ImGui::Begin("HUD", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Vida: %.0f", health);
        ImGui::Text("Oxigenio: %.0f%%", oxygen);
        ImGui::Text("Altitude: %.1f m", altitude);
        ImGui::Text("Municao: %d", ammo);
    }
    ImGui::End();

    const ImVec2 center(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);
    ImGui::GetBackgroundDrawList()->AddLine(
        ImVec2(center.x - 8, center.y), ImVec2(center.x + 8, center.y), IM_COL32(255, 255, 255, 200), 2.0f);
    ImGui::GetBackgroundDrawList()->AddLine(
        ImVec2(center.x, center.y - 8), ImVec2(center.x, center.y + 8), IM_COL32(255, 255, 255, 200), 2.0f);

    if (showMap) {
        ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x - 220, 10), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(200, 200), ImGuiCond_Always);
        if (ImGui::Begin("Mapa Lunar", nullptr, ImGuiWindowFlags_NoResize)) {
            ImGui::Text("Zona: Mare Tranquillitatis");
            ImGui::Text("Nave: LK-01");
        }
        ImGui::End();
    }
}

void HudRenderer::endFrame() {
    if (!m_initialized) return;
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

} // namespace engine::ui
