#include "mesh_renderer.hpp"

#include "shaders/sources.hpp"

#include "engine/core/log.hpp"
#include "engine/math/types.hpp"

#include <cstring>
#include <glm/gtc/matrix_transform.hpp>

#if defined(_WIN32)
#include "shader_compiler.hpp"
#endif

namespace engine::render {

namespace {

struct FrameUBO {
    math::Mat4 viewProjection;
    math::Mat4 model;
    math::Vec3 cameraPos;
    float time;
};

rhi::ShaderModuleDesc makeGlslModule(const char* source, rhi::ShaderStage stage) {
    rhi::ShaderModuleDesc desc;
    desc.stage = stage;
    desc.bytecode = {reinterpret_cast<const uint8_t*>(source),
                     reinterpret_cast<const uint8_t*>(source) + std::strlen(source)};
    return desc;
}

} // namespace

MeshRenderer::MeshRenderer(rhi::IDevice& device) : m_device(device) {
    m_cube = createCube(device, 2.0f);
    m_texture = createCheckerTexture(device);

    rhi::ShaderModulePtr vs;
    rhi::ShaderModulePtr fs;

    switch (device.backend()) {
    case rhi::BackendType::OpenGL:
    case rhi::BackendType::Vulkan:
        vs = device.createShaderModule(makeGlslModule(shaders::kBasicVertGlsl, rhi::ShaderStage::Vertex));
        fs = device.createShaderModule(makeGlslModule(shaders::kBasicFragGlsl, rhi::ShaderStage::Fragment));
        break;
#if defined(_WIN32)
    case rhi::BackendType::D3D12: {
        auto vsCompiled = compileHlsl(shaders::kBasicVertHlsl, "main", rhi::ShaderStage::Vertex);
        auto fsCompiled = compileHlsl(shaders::kBasicFragHlsl, "main", rhi::ShaderStage::Fragment);
        rhi::ShaderModuleDesc vsDesc{.stage = rhi::ShaderStage::Vertex, .bytecode = vsCompiled.bytecode};
        rhi::ShaderModuleDesc fsDesc{.stage = rhi::ShaderStage::Fragment, .bytecode = fsCompiled.bytecode};
        vs = device.createShaderModule(vsDesc);
        fs = device.createShaderModule(fsDesc);
        break;
    }
#endif
    default:
        throw std::runtime_error("Backend não suportado no MeshRenderer");
    }

    rhi::GraphicsPipelineDesc pipelineDesc;
    pipelineDesc.vertexShader = std::move(vs);
    pipelineDesc.fragmentShader = std::move(fs);
    pipelineDesc.bindings = {{0, sizeof(Vertex)}};
    pipelineDesc.attributes = {
        {0, rhi::Format::R8G8B8A8_UNORM, 0},
        {1, rhi::Format::R8G8B8A8_UNORM, 12},
        {2, rhi::Format::R8G8B8A8_UNORM, 24},
    };
    pipelineDesc.depthTest = true;
    pipelineDesc.depthWrite = true;
    m_pipeline = device.createGraphicsPipeline(pipelineDesc);

    m_uniformBuffer = device.createBuffer({
        .size = sizeof(FrameUBO),
        .usage = rhi::BufferUsage::Uniform,
    });

    core::Log::info("MeshRenderer inicializado — cubo PBR básico pronto");
}

MeshRenderer::~MeshRenderer() = default;

void MeshRenderer::draw(const math::Mat4& viewProjection, const math::Mat4& model,
                      const math::Vec3& cameraPos, float time) {
    FrameUBO ubo{viewProjection, model, cameraPos, time};
    m_uniformBuffer->upload(&ubo, sizeof(ubo));

    auto& cmd = m_device.commandBuffer();
    cmd.setPipeline(*m_pipeline);
    cmd.bindUniformBuffer(0, *m_uniformBuffer);
    cmd.bindTexture(1, *m_texture);
    cmd.setVertexBuffer(0, *m_cube.vertexBuffer);
    cmd.setIndexBuffer(*m_cube.indexBuffer);
    cmd.drawIndexed(m_cube.indexCount);
}

} // namespace engine::render
