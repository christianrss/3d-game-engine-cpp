#pragma once

#include "engine/ecs/components.hpp"
#include "engine/ecs/world.hpp"
#include "engine/math/camera.hpp"

struct SDL_Window;

namespace engine::ui {

/// @brief HUD ImGui: minimapa, altitude, munição, oxigênio.
class HudRenderer {
public:
    bool init(SDL_Window* window);
    void shutdown();
    void beginFrame(int displayWidth, int displayHeight);
    void draw(const ecs::World& world, const math::Camera& camera, bool showMap);
    void endFrame();

private:
    bool m_initialized = false;
    SDL_Window* m_window = nullptr;
};

} // namespace engine::ui
