#include "input.hpp"

#include <SDL3/SDL.h>

namespace engine::platform {

InputMap::InputMap() {
    bind(Action::MoveForward, SDLK_W);
    bind(Action::MoveBackward, SDLK_S);
    bind(Action::MoveLeft, SDLK_A);
    bind(Action::MoveRight, SDLK_D);
    bind(Action::Jump, SDLK_SPACE);
    bind(Action::Sprint, SDLK_LSHIFT);
    bind(Action::Fire, SDLK_F);
    bindMouse(Action::Fire, SDL_BUTTON_LEFT);
    bind(Action::Reload, SDLK_R);
    bind(Action::Interact, SDLK_E);
    bind(Action::ToggleMap, SDLK_M);
    bindMouse(Action::Throw, SDL_BUTTON_LEFT);
    bind(Action::RestartLevel, SDLK_R);
    bind(Action::NextLevel, SDLK_N);
    bind(Action::SkipCinematic, SDLK_SPACE);
    bind(Action::SelectStone1, SDLK_1);
    bind(Action::SelectStone2, SDLK_2);
    bind(Action::SelectStone3, SDLK_3);
    bind(Action::SelectStone4, SDLK_4);
    bind(Action::SelectStone5, SDLK_5);
}

void InputMap::bind(Action action, int keyCode) {
    m_bindings[static_cast<std::size_t>(action)] = keyCode;
    m_keyToAction[keyCode] = action;
}

void InputMap::bindMouse(Action action, int button) {
    m_mouseBindings[static_cast<std::size_t>(action)] = button;
    m_buttonToAction[button] = action;
}

void InputMap::onKeyDown(int keyCode) {
    const auto it = m_keyToAction.find(keyCode);
    if (it == m_keyToAction.end()) return;
    const auto idx = static_cast<std::size_t>(it->second);
    if (!m_held[idx]) {
        m_pressed[idx] = true;
    }
    m_held[idx] = true;
}

void InputMap::onKeyUp(int keyCode) {
    const auto it = m_keyToAction.find(keyCode);
    if (it == m_keyToAction.end()) return;
    m_held[static_cast<std::size_t>(it->second)] = false;
}

void InputMap::onMouseDown(int button) {
    const auto it = m_buttonToAction.find(button);
    if (it == m_buttonToAction.end()) return;
    const auto idx = static_cast<std::size_t>(it->second);
    if (!m_held[idx]) {
        m_pressed[idx] = true;
    }
    m_held[idx] = true;
}

void InputMap::onMouseUp(int button) {
    const auto it = m_buttonToAction.find(button);
    if (it == m_buttonToAction.end()) return;
    m_held[static_cast<std::size_t>(it->second)] = false;
}

bool InputMap::isActionDown(Action action) const {
    return m_held[static_cast<std::size_t>(action)];
}

bool InputMap::wasActionPressed(Action action) {
    const auto idx = static_cast<std::size_t>(action);
    const bool pressed = m_pressed[idx];
    m_pressed[idx] = false;
    return pressed;
}

void InputMap::endFrame() {
    m_mouseDeltaX = 0.0f;
    m_mouseDeltaY = 0.0f;
    m_scrollDelta = 0.0f;
    m_pressed.fill(false);
}

void InputMap::addMouseDelta(float dx, float dy) {
    m_mouseDeltaX += dx;
    m_mouseDeltaY += dy;
}

void InputMap::addScrollDelta(float delta) {
    m_scrollDelta += delta;
}

} // namespace engine::platform
