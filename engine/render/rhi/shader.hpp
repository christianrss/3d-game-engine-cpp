#pragma once

/// @brief Módulos de shader compilados por backend.

#include <memory>
#include <span>
#include <string>
#include <vector>

namespace engine::render::rhi {

enum class ShaderStage {
    Vertex,
    Fragment,
    Compute,
};

struct ShaderModuleDesc {
    ShaderStage stage = ShaderStage::Vertex;
    std::span<const uint8_t> bytecode;
    std::string entryPoint = "main";
};

class IShaderModule {
public:
    virtual ~IShaderModule() = default;
    [[nodiscard]] virtual ShaderStage stage() const = 0;
};

using ShaderModulePtr = std::unique_ptr<IShaderModule>;

} // namespace engine::render::rhi
