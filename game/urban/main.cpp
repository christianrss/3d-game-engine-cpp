#include "urban_game.hpp"

#include "engine/core/log.hpp"
#include "engine/render/rhi/types.hpp"

#include <cstdlib>
#include <string>

namespace {

engine::render::rhi::BackendType parseBackend(int argc, char** argv) {
    std::string backend;
    if (argc > 1) backend = argv[1];
    if (backend.empty()) {
        if (const char* env = std::getenv("ENGINE_BACKEND")) backend = env;
    }
    if (backend == "opengl") return engine::render::rhi::BackendType::OpenGL;
    if (backend == "d3d12") return engine::render::rhi::BackendType::D3D12;
    return engine::render::rhi::BackendType::Vulkan;
}

} // namespace

int main(int argc, char** argv) {
    engine::core::Log::init();

    engine::core::ApplicationConfig config;
    config.title = "Urban Slice — Open World Learning";
    config.width = 1280;
    config.height = 720;
    config.backend = parseBackend(argc, argv);
    config.vsync = true;

    game::urban::UrbanGame app(config);
    return app.run();
}
