#pragma once

#include "rhi/shader.hpp"

#include <string>
#include <vector>

namespace engine::render {

struct CompiledShader {
    rhi::ShaderStage stage = rhi::ShaderStage::Vertex;
    std::vector<uint8_t> bytecode;
    std::string source; // GLSL para OpenGL
};

/// Compila HLSL para bytecode D3D12 (DXBC).
CompiledShader compileHlsl(const char* source, const char* entry, rhi::ShaderStage stage);

} // namespace engine::render
