#pragma once

#include <array>
#include <string>
#include <unordered_map>

namespace engine::platform {

enum class Action {
    MoveForward,
    MoveBackward,
    MoveLeft,
    MoveRight,
    Jump,
    Sprint,
    Fire,
    Reload,
    Interact,
    ToggleMap,
    Throw,
    RestartLevel,
    NextLevel,
    SkipCinematic,
    SelectStone1,
    SelectStone2,
    SelectStone3,
    SelectStone4,
    SelectStone5,
    Count
};

/// @brief Mapeamento de ações para teclas SDL (configurável).
class InputMap {
public:
    InputMap();

    void bind(Action action, int keyCode);
    void bindMouse(Action action, int button);
    void onKeyDown(int keyCode);
    void onKeyUp(int keyCode);
    void onMouseDown(int button);
    void onMouseUp(int button);

    [[nodiscard]] bool isActionDown(Action action) const;
    [[nodiscard]] bool wasActionPressed(Action action);
    void endFrame();

    void addMouseDelta(float dx, float dy);
    void addScrollDelta(float delta);
    [[nodiscard]] float mouseDeltaX() const { return m_mouseDeltaX; }
    [[nodiscard]] float mouseDeltaY() const { return m_mouseDeltaY; }
    [[nodiscard]] float scrollDelta() const { return m_scrollDelta; }

private:
    std::array<int, static_cast<std::size_t>(Action::Count)> m_bindings{};
    std::unordered_map<int, Action> m_keyToAction;
    std::array<int, static_cast<std::size_t>(Action::Count)> m_mouseBindings{};
    std::unordered_map<int, Action> m_buttonToAction;
    std::array<bool, static_cast<std::size_t>(Action::Count)> m_held{};
    std::array<bool, static_cast<std::size_t>(Action::Count)> m_pressed{};
    float m_mouseDeltaX = 0.0f;
    float m_mouseDeltaY = 0.0f;
    float m_scrollDelta = 0.0f;
};

} // namespace engine::platform
