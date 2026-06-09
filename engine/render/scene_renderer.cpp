#include "scene_renderer.hpp"

#include "shaders/sources.hpp"

#include "engine/core/log.hpp"
#include "engine/ecs/components.hpp"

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
    math::Vec3 sunDir{0.4f, 0.8f, 0.2f};
    float sunIntensity = 1.2f;
    math::Vec3 sunColor{3.0f, 3.0f, 2.8f};
    float exposure = 1.1f;
    math::Vec3 ambient{0.03f, 0.035f, 0.05f};
    float pad = 0.0f;
};

struct MaterialUBO {
    math::Vec4 tint;
    float metallic;
    float roughness;
    math::Vec2 pad{0.0f};
};

rhi::ShaderModuleDesc makeGlslModule(const char* source, rhi::ShaderStage stage) {
    rhi::ShaderModuleDesc desc;
    desc.stage = stage;
    desc.bytecode = {reinterpret_cast<const uint8_t*>(source),
                     reinterpret_cast<const uint8_t*>(source) + std::strlen(source)};
    return desc;
}

rhi::PipelinePtr buildPipeline(rhi::IDevice& device, const char* fragSource,
                               const std::vector<std::pair<uint32_t, std::string>>& outputs) {
    auto vs = device.createShaderModule(makeGlslModule(shaders::kBasicVertGlsl, rhi::ShaderStage::Vertex));
    auto fs = device.createShaderModule(makeGlslModule(fragSource, rhi::ShaderStage::Fragment));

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
    pipelineDesc.fragmentOutputs = outputs;
    return device.createGraphicsPipeline(pipelineDesc);
}

} // namespace

SceneRenderer::SceneRenderer(rhi::IDevice& device) : m_device(device), m_cache(device) {
    switch (device.backend()) {
    case rhi::BackendType::OpenGL:
    case rhi::BackendType::Vulkan:
        m_forwardPipeline = buildPipeline(device, shaders::kPbrForwardFragGlsl, {});
        m_gbufferPipeline = buildPipeline(device, shaders::kGBufferFragGlsl, {
            {0, "outAlbedo"}, {1, "outNormal"}, {2, "outMaterial"},
        });
        break;
#if defined(_WIN32)
    case rhi::BackendType::D3D12: {
        auto vsCompiled = compileHlsl(shaders::kBasicVertHlsl, "main", rhi::ShaderStage::Vertex);
        auto fsCompiled = compileHlsl(shaders::kBasicFragHlsl, "main", rhi::ShaderStage::Fragment);
        rhi::ShaderModuleDesc vsDesc{.stage = rhi::ShaderStage::Vertex, .bytecode = vsCompiled.bytecode};
        rhi::ShaderModuleDesc fsDesc{.stage = rhi::ShaderStage::Fragment, .bytecode = fsCompiled.bytecode};
        auto vs = device.createShaderModule(vsDesc);
        auto fs = device.createShaderModule(fsDesc);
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
        m_forwardPipeline = device.createGraphicsPipeline(pipelineDesc);
        m_gbufferPipeline = device.createGraphicsPipeline(pipelineDesc);
        break;
    }
#endif
    default:
        throw std::runtime_error("Backend não suportado no SceneRenderer");
    }

    m_frameUbo = device.createBuffer({.size = sizeof(FrameUBO), .usage = rhi::BufferUsage::Uniform});
    m_materialUbo = device.createBuffer({.size = sizeof(MaterialUBO), .usage = rhi::BufferUsage::Uniform});

    core::Log::info("SceneRenderer pronto — forward PBR");
}

SceneRenderer::~SceneRenderer() = default;

void SceneRenderer::setLighting(const math::Vec3& sunDir, const math::Vec3& sunColor, float intensity,
                                const math::Vec3& ambient, float exposure) {
    m_sunDir = sunDir;
    m_sunColor = sunColor;
    m_sunIntensity = intensity;
    m_ambient = ambient;
    m_exposure = exposure;
}

void SceneRenderer::drawMesh(const CachedMesh& mesh, const math::Mat4& model, const math::Mat4& viewProjection,
                             const math::Vec3& cameraPos, float time, SceneRenderPass pass) {
    FrameUBO frame{};
    frame.viewProjection = viewProjection;
    frame.model = model;
    frame.cameraPos = cameraPos;
    frame.time = time;
    frame.sunDir = m_sunDir;
    frame.sunIntensity = m_sunIntensity;
    frame.sunColor = m_sunColor;
    frame.exposure = m_exposure;
    frame.ambient = m_ambient;
    m_frameUbo->upload(&frame, sizeof(frame));

    MaterialUBO material{mesh.tint, mesh.metallic, mesh.roughness};
    m_materialUbo->upload(&material, sizeof(material));

    auto& cmd = m_device.commandBuffer();
    cmd.setPipeline(pass == SceneRenderPass::GBuffer ? *m_gbufferPipeline : *m_forwardPipeline);
    cmd.bindUniformBuffer(0, *m_frameUbo);
    cmd.bindUniformBuffer(1, *m_materialUbo);
    cmd.bindTexture(1, *mesh.albedo);
    cmd.bindTexture(2, *mesh.normal);
    cmd.bindTexture(3, *mesh.metallicRoughness);
    cmd.setVertexBuffer(0, *mesh.primitive.vertexBuffer);
    cmd.setIndexBuffer(*mesh.primitive.indexBuffer);
    cmd.drawIndexed(mesh.primitive.indexCount);
}

void SceneRenderer::drawWorld(const ecs::World& world, const math::Mat4& viewProjection,
                              const math::Camera& camera, float time, SceneRenderPass pass) {
    const auto& meshes = world.components<ecs::MeshComponent>();
    const auto& transforms = world.components<ecs::TransformComponent>();

    for (const ecs::EntityId id : meshes.entities()) {
        const auto* meshComp = meshes.get(id);
        const auto* transform = transforms.get(id);
        if (!meshComp || !transform) continue;
        if (meshComp->meshPath.find("fps_arm") != std::string::npos) continue;

        const CachedMesh& mesh = m_cache.get(meshComp->meshPath, meshComp->materialPath);
        drawMesh(mesh, transform->world.matrix(), viewProjection, camera.position, time, pass);
    }
}

void SceneRenderer::drawProjectiles(const ecs::World& world, const math::Mat4& viewProjection,
                                    const math::Camera& camera, float time) {
    const auto& projectiles = world.components<ecs::ProjectileComponent>();
    const auto& transforms = world.components<ecs::TransformComponent>();
    const CachedMesh& bulletMesh = m_cache.get("builtin/projectile");
    for (const ecs::EntityId id : projectiles.entities()) {
        const auto* transform = transforms.get(id);
        if (!transform) continue;
        math::Transform t = transform->world;
        t.scale = {0.15f, 0.15f, 0.15f};
        drawMesh(bulletMesh, t.matrix(), viewProjection, camera.position, time, SceneRenderPass::Forward);
    }
}

void SceneRenderer::drawViewModel(const ecs::World& world, ecs::Entity player,
                                  const math::Mat4& viewProjection, const math::Camera& camera, float time) {
    const auto* viewmodel = world.getComponent<ecs::ViewModelComponent>(player);
    if (!viewmodel) return;

    const CachedMesh& mesh = m_cache.get(viewmodel->meshPath);
    math::Transform vm;
    vm.position = camera.position + camera.forward() * 0.45f + camera.right() * 0.22f - camera.up() * 0.18f;
    vm.scale = {0.35f, 0.35f, 0.5f};
    drawMesh(mesh, vm.matrix(), viewProjection, camera.position, time, SceneRenderPass::Forward);
}

} // namespace engine::render
