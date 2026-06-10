#pragma once

/// @brief Wrapper didático sobre SDL3 para janela, eventos e handles nativos.
/// O handle nativo é repassado ao RHI (HWND, X11, etc.).

#include <functional>
#include <string>

struct SDL_Window;

namespace engine::platform {

enum class WindowEventType {
    Quit,
    Resized,
    KeyDown,
    KeyUp,
    MouseMotion,
    MouseButtonDown,
    MouseButtonUp,
    MouseWheel,
};

struct WindowEvent {
    WindowEventType type = WindowEventType::Quit;
    int width = 0;
    int height = 0;
    int keyCode = 0;
    bool keyRepeat = false;
    float mouseX = 0.0f;
    float mouseY = 0.0f;
    float mouseDeltaX = 0.0f;
    float mouseDeltaY = 0.0f;
    int mouseButton = 0;
    float scrollY = 0.0f;
};

using WindowEventCallback = std::function<void(const WindowEvent&)>;

class Window {
public:
    Window(std::string title, int width, int height);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool create(bool useOpenGL = false);
    void destroy();
    void pollEvents(const WindowEventCallback& callback);

    [[nodiscard]] void* nativeHandle() const;
    [[nodiscard]] SDL_Window* sdlWindow() const { return m_window; }
    [[nodiscard]] int width() const { return m_width; }
    [[nodiscard]] int height() const { return m_height; }
    void drawableSize(int& outWidth, int& outHeight) const;

    void setMouseCapture(bool capture);
    void setRelativeMouseMode(bool relative);

private:
    std::string m_title;
    int m_width;
    int m_height;
    SDL_Window* m_window = nullptr;
};

} // namespace engine::platform
