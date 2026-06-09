#pragma once

#include <fmt/format.h>
#include <spdlog/spdlog.h>

namespace engine::core {

template<typename... Args>
void Log::trace(const char* fmt, Args&&... args) {
    spdlog::trace(fmt::runtime(fmt), std::forward<Args>(args)...);
}

template<typename... Args>
void Log::info(const char* fmt, Args&&... args) {
    spdlog::info(fmt::runtime(fmt), std::forward<Args>(args)...);
}

template<typename... Args>
void Log::warn(const char* fmt, Args&&... args) {
    spdlog::warn(fmt::runtime(fmt), std::forward<Args>(args)...);
}

template<typename... Args>
void Log::error(const char* fmt, Args&&... args) {
    spdlog::error(fmt::runtime(fmt), std::forward<Args>(args)...);
}

} // namespace engine::core
