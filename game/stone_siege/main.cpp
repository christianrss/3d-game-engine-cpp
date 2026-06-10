#include "stone_siege_game.hpp"

#include "engine/core/log.hpp"

#include <cstdlib>
#include <string>

namespace {

engine::render::rhi::BackendType parseBackend(const char* value) {
    if (!value) {
#ifdef ENGINE_BACKEND_D3D12
        return engine::render::rhi::BackendType::D3D12;
#elif defined(ENGINE_BACKEND_OPENGL)
        return engine::render::rhi::BackendType::OpenGL;
#else
        return engine::render::rhi::BackendType::Vulkan;
#endif
    }

    const std::string arg = value;
    if (arg == "d3d12" || arg == "D3D12") return engine::render::rhi::BackendType::D3D12;
    if (arg == "vulkan" || arg == "VULKAN") return engine::render::rhi::BackendType::Vulkan;
    if (arg == "opengl" || arg == "OPENGL") return engine::render::rhi::BackendType::OpenGL;
    return engine::render::rhi::BackendType::Vulkan;
}

} // namespace

int main(int argc, char* argv[]) {
    engine::core::Log::init();

    engine::core::ApplicationConfig config;
    config.title = "Stone Siege — Lunar Engine";
    config.width = 1600;
    config.height = 900;
    config.backend = argc > 1 ? parseBackend(argv[1]) : parseBackend(std::getenv("ENGINE_BACKEND"));

    game::stone_siege::StoneSiegeGame app(config);
    return app.run();
}
