#pragma once

/// @brief Pipeline gráfico: shaders + estado de renderização.

#include "shader.hpp"
#include "types.hpp"

#include <memory>
#include <vector>

namespace engine::render::rhi {

struct VertexAttribute {
    uint32_t location = 0;
    Format format = Format::R8G8B8A8_UNORM;
    uint32_t offset = 0;
};

struct VertexBinding {
    uint32_t binding = 0;
    uint32_t stride = 0;
};

struct GraphicsPipelineDesc {
    ShaderModulePtr vertexShader;
    ShaderModulePtr fragmentShader;
    std::vector<VertexBinding> bindings;
    std::vector<VertexAttribute> attributes;
    PrimitiveTopology topology = PrimitiveTopology::TriangleList;
    Format colorFormat = Format::R8G8B8A8_UNORM;
    Format depthFormat = Format::D32_SFLOAT;
    bool depthTest = true;
    bool depthWrite = true;
    /// Saídas MRT do fragment shader (location, nome) — OpenGL: glBindFragDataLocation.
    std::vector<std::pair<uint32_t, std::string>> fragmentOutputs;
};

class IPipeline {
public:
    virtual ~IPipeline() = default;
};

using PipelinePtr = std::unique_ptr<IPipeline>;

} // namespace engine::render::rhi
