#include "lua_vm.hpp"

#include "engine/core/log.hpp"

#include <sol/sol.hpp>

#include <filesystem>
#include <memory>

namespace engine::script {

struct LuaVm::Impl {
    sol::state lua;
    bool onInitBound = false;
    bool onUpdateBound = false;
    bool onDroneDestroyedBound = false;
    float sceneTime = 0.0f;
};

LuaVm::LuaVm() : m_impl(new Impl()) {
    m_impl->lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string, sol::lib::table);
    m_impl->lua["log"] = [](const std::string& msg) { core::Log::info("[Lua] {}", msg); };
}

LuaVm::~LuaVm() {
    delete m_impl;
}

bool LuaVm::loadScript(const std::string& path) {
    if (!std::filesystem::exists(path)) {
        core::Log::warn("Script Lua não encontrado: {}", path);
        return false;
    }

    const sol::protected_function_result result = m_impl->lua.safe_script_file(path);
    if (!result.valid()) {
        sol::error err = result;
        core::Log::error("Lua erro ao carregar '{}': {}", path, err.what());
        return false;
    }

    m_impl->onInitBound = m_impl->lua["on_init"].valid();
    m_impl->onUpdateBound = m_impl->lua["on_update"].valid();
    m_impl->onDroneDestroyedBound = m_impl->lua["on_drone_destroyed"].valid();
    core::Log::info("Script Lua carregado: {}", path);
    return true;
}

void LuaVm::callOnInit() {
    if (!m_impl->onInitBound) return;
    m_impl->lua["on_init"]();
}

void LuaVm::callOnUpdate(float dt) {
    m_impl->sceneTime += dt;
    m_impl->lua["scene_time"] = m_impl->sceneTime;
    if (!m_impl->onUpdateBound) return;
    m_impl->lua["on_update"](dt);
}

void LuaVm::callOnDroneDestroyed() {
    if (!m_impl->onDroneDestroyedBound) return;
    m_impl->lua["on_drone_destroyed"]();
}

} // namespace engine::script
