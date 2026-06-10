#include "window.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_properties.h>

namespace engine::platform {

Window::Window(std::string title, int width, int height)
    : m_title(std::move(title))
    , m_width(width)
    , m_height(height) {}

Window::~Window() {
    destroy();
}

bool Window::create(bool useOpenGL) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMEPAD)) {
        return false;
    }

    Uint32 flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (useOpenGL) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        flags |= SDL_WINDOW_OPENGL;
    }

    m_window = SDL_CreateWindow(
        m_title.c_str(),
        m_width,
        m_height,
        flags
    );

    return m_window != nullptr;
}

void Window::destroy() {
    if (m_window) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
    SDL_Quit();
}

void Window::pollEvents(const WindowEventCallback& callback) {
    SDL_Event event{};
    while (SDL_PollEvent(&event)) {
        WindowEvent engineEvent{};

        switch (event.type) {
        case SDL_EVENT_QUIT:
            engineEvent.type = WindowEventType::Quit;
            callback(engineEvent);
            break;

        case SDL_EVENT_WINDOW_RESIZED:
            m_width = event.window.data1;
            m_height = event.window.data2;
            engineEvent.type = WindowEventType::Resized;
            engineEvent.width = m_width;
            engineEvent.height = m_height;
            callback(engineEvent);
            break;

        case SDL_EVENT_KEY_DOWN:
            engineEvent.type = WindowEventType::KeyDown;
            engineEvent.keyCode = static_cast<int>(event.key.key);
            engineEvent.keyRepeat = event.key.repeat;
            callback(engineEvent);
            break;

        case SDL_EVENT_KEY_UP:
            engineEvent.type = WindowEventType::KeyUp;
            engineEvent.keyCode = static_cast<int>(event.key.key);
            callback(engineEvent);
            break;

        case SDL_EVENT_MOUSE_MOTION:
            engineEvent.type = WindowEventType::MouseMotion;
            engineEvent.mouseX = event.motion.x;
            engineEvent.mouseY = event.motion.y;
            engineEvent.mouseDeltaX = event.motion.xrel;
            engineEvent.mouseDeltaY = event.motion.yrel;
            callback(engineEvent);
            break;

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            engineEvent.type = WindowEventType::MouseButtonDown;
            engineEvent.mouseButton = event.button.button;
            callback(engineEvent);
            break;

        case SDL_EVENT_MOUSE_BUTTON_UP:
            engineEvent.type = WindowEventType::MouseButtonUp;
            engineEvent.mouseButton = event.button.button;
            callback(engineEvent);
            break;

        case SDL_EVENT_MOUSE_WHEEL:
            engineEvent.type = WindowEventType::MouseWheel;
            engineEvent.scrollY = event.wheel.y;
            callback(engineEvent);
            break;

        default:
            break;
        }
    }
}

void* Window::nativeHandle() const {
    if (!m_window) {
        return nullptr;
    }
    return m_window;
}

void Window::setMouseCapture(bool capture) {
    if (m_window) {
        SDL_SetWindowMouseGrab(m_window, capture);
    }
}

void Window::setRelativeMouseMode(bool relative) {
    if (m_window) {
        SDL_SetWindowRelativeMouseMode(m_window, relative);
    }
}

void Window::drawableSize(int& outWidth, int& outHeight) const {
    if (m_window) {
        SDL_GetWindowSizeInPixels(m_window, &outWidth, &outHeight);
    } else {
        outWidth = m_width;
        outHeight = m_height;
    }
}

} // namespace engine::platform
