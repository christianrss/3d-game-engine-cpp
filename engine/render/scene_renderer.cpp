#include "scene_renderer.hpp"

#include "shaders/sources.hpp"

#include "engine/core/log.hpp"
#include "engine/ecs/components.hpp"

#include <cmath>
#include <cstring>
#include <glm/gtc/matrix_transform.hpp>

#if defined(_WIN32)
#include "shader_compiler.hpp"
#endif

#if ENGINE_BACKEND_OPENGL
#include <glad/glad.h>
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
    float emissive;
    float pad{0.0f};
};

struct ShadowDrawUBO {
    math::Mat4 lightViewProj;
    math::Mat4 model;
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
        m_forwardPipeline = buildPipeline(device, shaders::kPbrForwardShadowFragGlsl, {});
        m_laserPipeline = buildPipeline(device, shaders::kLaserBeamFragGlsl, {});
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
    m_shadowDrawUbo = device.createBuffer({.size = sizeof(ShadowDrawUBO), .usage = rhi::BufferUsage::Uniform});

    core::Log::info("SceneRenderer pronto — forward PBR + laser + sombras");
}

SceneRenderer::~SceneRenderer() = default;

void SceneRenderer::setLighting(const math::Vec3& sunDir, const math::Vec3& sunColor, float intensity,
                                const math::Vec3& ambient, float exposure, float fogDensity) {
    m_sunDir = sunDir;
    m_sunColor = sunColor;
    m_sunIntensity = intensity;
    m_ambient = ambient;
    m_exposure = exposure;
    m_fogDensity = fogDensity;
}

void SceneRenderer::drawMesh(const CachedMesh& mesh, const math::Mat4& model, const math::Mat4& viewProjection,
                             const math::Vec3& cameraPos, float time, SceneRenderPass pass,
                             const math::Vec4& tint, float metallic, float roughness, float emissive) {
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
    frame.pad = m_fogDensity;
    m_frameUbo->upload(&frame, sizeof(frame));

    MaterialUBO material{tint, metallic, roughness, emissive, 0.0f};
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
    const auto& enemies = world.components<ecs::EnemyTag>();

    for (const ecs::EntityId id : meshes.entities()) {
        const auto* meshComp = meshes.get(id);
        const auto* transform = transforms.get(id);
        if (!meshComp || !transform) continue;
        if (meshComp->meshPath.find("fps_arm") != std::string::npos
            || meshComp->meshPath.find("damaged_helmet") != std::string::npos) continue;

        const CachedMesh& mesh = m_cache.get(meshComp->meshPath, meshComp->materialPath);
        math::Vec4 tint = mesh.tint;
        float metallic = mesh.metallic;
        float roughness = mesh.roughness;
        float emissive = 0.0f;
        if (enemies.get(id)) {
            const float pulse = 0.85f + 0.15f * std::sin(time * 6.0f);
            tint = {1.4f * pulse, 0.35f * pulse, 0.15f * pulse, 1.0f};
            metallic = 0.55f;
            roughness = 0.18f;
            emissive = 5.0f * pulse;
        }
        drawMesh(mesh, transform->world.matrix(), viewProjection, camera.position, time, pass,
                 tint, metallic, roughness, emissive);
    }
}

void SceneRenderer::drawProjectiles(const ecs::World& world, const math::Mat4& viewProjection,
                                    const math::Camera& camera, float time) {
    const auto& projectiles = world.components<ecs::ProjectileComponent>();
    const auto& transforms = world.components<ecs::TransformComponent>();
    const CachedMesh& bulletMesh = m_cache.get("builtin/projectile");
    for (const ecs::EntityId id : projectiles.entities()) {
        const auto* projectile = projectiles.get(id);
        const auto* transform = transforms.get(id);
        if (!projectile || !transform || projectile->isLaser) continue;
        math::Transform t = transform->world;
        t.scale = {0.35f, 0.35f, 0.8f};
        drawMesh(bulletMesh, t.matrix(), viewProjection, camera.position, time, SceneRenderPass::Forward,
                 bulletMesh.tint, bulletMesh.metallic, bulletMesh.roughness);
    }
}

void SceneRenderer::drawLasers(const ecs::World& world, const math::Mat4& viewProjection,
                               const math::Camera& camera, float time) {
    if (!m_laserPipeline) return;

    const auto& projectiles = world.components<ecs::ProjectileComponent>();
    const auto& transforms = world.components<ecs::TransformComponent>();
    const CachedMesh& boltMesh = m_cache.get("builtin/laser_bolt");

#if ENGINE_BACKEND_OPENGL
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
#endif

    for (const ecs::EntityId id : projectiles.entities()) {
        const auto* projectile = projectiles.get(id);
        const auto* transform = transforms.get(id);
        if (!projectile || !transform || !projectile->isLaser) continue;

        const math::Vec3 dir = math::normalize(projectile->direction);
        const math::Vec3 up = std::abs(dir.y) < 0.99f ? math::Vec3(0.0f, 1.0f, 0.0f) : math::Vec3(1.0f, 0.0f, 0.0f);
        const math::Vec3 right = math::normalize(glm::cross(up, dir));
        const math::Vec3 realUp = glm::cross(dir, right);
        const math::Mat3 rotMat(right, realUp, dir);
        const math::Quat rot = glm::normalize(glm::quat_cast(rotMat));

        math::Transform t;
        t.position = transform->world.position;
        t.rotation = rot;
        t.scale = {1.0f, 1.0f, projectile->beamLength / 2.5f};

        FrameUBO frame{};
        frame.viewProjection = viewProjection;
        frame.model = t.matrix();
        frame.cameraPos = camera.position;
        frame.time = time;
        m_frameUbo->upload(&frame, sizeof(frame));

        MaterialUBO material{{0.35f, 0.95f, 1.0f, 0.95f}, 0.0f, 0.0f};
        m_materialUbo->upload(&material, sizeof(material));

        auto& cmd = m_device.commandBuffer();
        cmd.setPipeline(*m_laserPipeline);
        cmd.bindUniformBuffer(0, *m_frameUbo);
        cmd.bindUniformBuffer(1, *m_materialUbo);
        cmd.setVertexBuffer(0, *boltMesh.primitive.vertexBuffer);
        cmd.setIndexBuffer(*boltMesh.primitive.indexBuffer);
        cmd.drawIndexed(boltMesh.primitive.indexCount);
    }

#if ENGINE_BACKEND_OPENGL
    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_BLEND);
#endif
}

void SceneRenderer::drawWorldShadow(const ecs::World& world, const math::Mat4& lightViewProj, float time) {
    (void)time;
    const auto& meshes = world.components<ecs::MeshComponent>();
    const auto& transforms = world.components<ecs::TransformComponent>();

    for (const ecs::EntityId id : meshes.entities()) {
        const auto* meshComp = meshes.get(id);
        const auto* transform = transforms.get(id);
        if (!meshComp || !transform) continue;
        if (meshComp->meshPath.find("fps_arm") != std::string::npos
            || meshComp->meshPath.find("damaged_helmet") != std::string::npos) continue;
        if (meshComp->meshPath.find("earth") != std::string::npos) continue;

        const CachedMesh& mesh = m_cache.get(meshComp->meshPath, meshComp->materialPath);
        ShadowDrawUBO ubo{lightViewProj, transform->world.matrix()};
        m_shadowDrawUbo->upload(&ubo, sizeof(ubo));

        auto& cmd = m_device.commandBuffer();
        cmd.bindUniformBuffer(0, *m_shadowDrawUbo);
        cmd.setVertexBuffer(0, *mesh.primitive.vertexBuffer);
        cmd.setIndexBuffer(*mesh.primitive.indexBuffer);
        cmd.drawIndexed(mesh.primitive.indexCount);
    }
}

void SceneRenderer::drawViewModel(const ecs::World& world, ecs::Entity player,
                                  const math::Mat4& viewProjection, const math::Camera& camera, float time) {
    const auto* viewmodel = world.getComponent<ecs::ViewModelComponent>(player);
    const auto* ctrl = world.getComponent<ecs::CharacterControllerComponent>(player);
    if (!viewmodel) return;

    const CachedMesh& laserMesh = m_cache.get(viewmodel->meshPath);
    const math::Vec4 laserTint{0.82f, 0.88f, 0.95f, 1.0f};
    constexpr float laserMetallic = 0.6f;
    constexpr float laserRoughness = 0.22f;
    constexpr float laserEmissive = 0.35f;

    const float bobPhase = ctrl ? ctrl->bobPhase : time;
    const bool moving = ctrl && ctrl->isMoving;
    const float bobY = std::sin(bobPhase) * (moving ? 0.05f : 0.012f);
    const float bobX = std::cos(bobPhase * 0.5f) * (moving ? 0.025f : 0.006f);
    const float fireKick = viewmodel->currentAnimation == viewmodel->animationFire
                               ? std::max(0.0f, 0.08f - viewmodel->animationTime * 0.5f)
                               : 0.0f;

    const math::Vec3 animOff = viewmodel->animOffset;
    const math::Vec3 animRot = viewmodel->animRotation;

    math::Transform vm;
    vm.position = camera.position + camera.forward() * (0.42f - fireKick - viewmodel->recoilKick * 0.06f - animOff.z)
                + camera.right() * (0.20f + bobX + viewmodel->swayRoll + animOff.x)
                - camera.up() * (0.16f - bobY + viewmodel->swayPitch - animOff.y);
    vm.rotation = glm::angleAxis(camera.yaw + animRot.y, math::Vec3(0.0f, 1.0f, 0.0f))
                * glm::angleAxis(camera.pitch + viewmodel->recoilKick * 0.08f + animRot.x, math::Vec3(1.0f, 0.0f, 0.0f))
                * glm::angleAxis(animRot.z, math::Vec3(0.0f, 0.0f, 1.0f));
    const bool isHelmet = viewmodel->meshPath.find("damaged_helmet") != std::string::npos;
    vm.scale = isHelmet ? math::Vec3{0.13f, 0.13f, 0.13f} : math::Vec3{1.0f, 1.0f, 1.0f};
    const math::Vec4 vmTint = isHelmet ? math::Vec4{0.95f, 0.97f, 1.0f, 1.0f} : laserTint;
    const float vmEmissive = isHelmet ? 0.15f : laserEmissive;
    drawMesh(laserMesh, vm.matrix(), viewProjection, camera.position, time, SceneRenderPass::Forward,
             vmTint, laserMetallic, laserRoughness, vmEmissive);
}

} // namespace engine::render
