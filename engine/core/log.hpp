#pragma once

/// @brief Sistema de logging centralizado da engine.
/// Usa spdlog por baixo; mensagens em português nos subsistemas de gameplay.
/// Ver docs/pt-BR/01-arquitetura.md

#include <memory>

namespace engine::core {

class Log {
public:
    static void init();
    static void shutdown();

    template<typename... Args>
    static void trace(const char* fmt, Args&&... args);

    template<typename... Args>
    static void info(const char* fmt, Args&&... args);

    template<typename... Args>
    static void warn(const char* fmt, Args&&... args);

    template<typename... Args>
    static void error(const char* fmt, Args&&... args);
};

} // namespace engine::core

#include "log.inl"
