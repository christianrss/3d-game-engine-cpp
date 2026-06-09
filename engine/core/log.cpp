#include "log.hpp"

#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

namespace engine::core {

void Log::init() {
    if (spdlog::default_logger() != nullptr) {
        return;
    }
    auto console = spdlog::stdout_color_mt("lunar");
    spdlog::set_default_logger(console);
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");
    spdlog::set_level(spdlog::level::trace);
}

void Log::shutdown() {
    spdlog::shutdown();
}

} // namespace engine::core
