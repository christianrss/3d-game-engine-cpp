#pragma once

/// @brief Ciclo de vida principal da aplicação: init → update → render → shutdown.
/// Orquestra janela SDL e dispositivo gráfico RHI.

#include "time.hpp"
#include "engine/render/rhi/types.hpp"

#include <memory>
#include <string>

namespace engine::platform {
struct WindowEvent;
}

namespace engine::platform {
class Window;
}

namespace engine::render::rhi {
class IDevice;
enum class BackendType;
}

namespace engine::core {

struct ApplicationConfig {
    std::string title = "Lunar Engine";
    int width = 1280;
    int height = 720;
    render::rhi::BackendType backend = render::rhi::BackendType::Vulkan;
    bool vsync = true;
};

class Application {
public:
    explicit Application(ApplicationConfig config);
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    int run();

protected:
    virtual void onInit() {}
    virtual void onUpdate(float dt) {}
    virtual void onRender() {}
    virtual void onShutdown() {}
    virtual void onWindowEvent(const platform::WindowEvent& event) { (void)event; }

    [[nodiscard]] platform::Window& window() { return *m_window; }
    [[nodiscard]] render::rhi::IDevice& device() { return *m_device; }
    [[nodiscard]] float deltaTime() const { return m_time.deltaTime(); }
    [[nodiscard]] Time& time() { return m_time; }

private:
    bool init();
    void shutdown();
    void processEvents();

    ApplicationConfig m_config;
    std::unique_ptr<platform::Window> m_window;
    std::unique_ptr<render::rhi::IDevice> m_device;
    Time m_time;
    bool m_running = false;
};

} // namespace engine::core
