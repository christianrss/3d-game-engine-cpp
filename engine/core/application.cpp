#include "application.hpp"

#include "log.hpp"
#include "engine/platform/window.hpp"
#include "engine/render/rhi/device.hpp"
#include "engine/render/rhi/factory.hpp"

namespace engine::core {

Application::Application(ApplicationConfig config)
    : m_config(std::move(config)) {}

Application::~Application() {
    shutdown();
}

int Application::run() {
    if (!init()) {
        return 1;
    }

    m_running = true;
    m_time.reset();

    while (m_running) {
        processEvents();
        const float dt = m_time.tick();
        onUpdate(dt);
        onRender();
    }

    shutdown();
    return 0;
}

bool Application::init() {
    Log::init();
    Log::info("Inicializando Lunar Engine — backend {}", backendTypeName(m_config.backend));

    m_window = std::make_unique<platform::Window>(m_config.title, m_config.width, m_config.height);
    const bool useOpenGL = m_config.backend == render::rhi::BackendType::OpenGL;
    if (!m_window->create(useOpenGL)) {
        Log::error("Falha ao criar janela SDL");
        return false;
    }

    render::rhi::DeviceDesc deviceDesc{
        .backend = m_config.backend,
        .window = m_window->nativeHandle(),
        .width = m_config.width,
        .height = m_config.height,
        .vsync = m_config.vsync,
    };

    m_device = render::rhi::createDevice(deviceDesc);
    if (!m_device) {
        Log::error("Falha ao criar dispositivo gráfico");
        return false;
    }

    onInit();
    return true;
}

void Application::shutdown() {
    if (m_device) {
        onShutdown();
        m_device.reset();
    }
    if (m_window) {
        m_window->destroy();
        m_window.reset();
    }
    Log::shutdown();
}

void Application::processEvents() {
    m_window->pollEvents([this](const platform::WindowEvent& event) {
        if (event.type == platform::WindowEventType::Quit) {
            m_running = false;
        }
        if (event.type == platform::WindowEventType::Resized) {
            m_device->resize(event.width, event.height);
        }
        onWindowEvent(event);
    });
}

} // namespace engine::core
