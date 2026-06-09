#pragma once

/// @brief Cadeia de buffers de apresentação (swapchain).

#include "types.hpp"

namespace engine::render::rhi {

class ISwapchain {
public:
    virtual ~ISwapchain() = default;
    [[nodiscard]] virtual int width() const = 0;
    [[nodiscard]] virtual int height() const = 0;
    virtual void resize(int width, int height) = 0;
    virtual void acquireNextImage() = 0;
    virtual void present() = 0;
};

} // namespace engine::render::rhi
