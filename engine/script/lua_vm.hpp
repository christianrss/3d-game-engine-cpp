#pragma once

#include <string>

struct lua_State;

namespace engine::script {

/// @brief Runtime Lua para lógica de gameplay Moon Ops (sol2).
class LuaVm {
public:
    LuaVm();
    ~LuaVm();

    LuaVm(const LuaVm&) = delete;
    LuaVm& operator=(const LuaVm&) = delete;

    bool loadScript(const std::string& path);
    void callOnInit();
    void callOnUpdate(float dt);
    void callOnDroneDestroyed();

private:
    struct Impl;
    Impl* m_impl = nullptr;
};

} // namespace engine::script
