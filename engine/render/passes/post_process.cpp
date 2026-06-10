#include "post_process.hpp"

#include "../shaders/sources.hpp"

#include "engine/core/log.hpp"
#include "engine/math/types.hpp"

#if ENGINE_BACKEND_OPENGL
#include <glad/glad.h>
#endif

namespace engine::render::passes {

namespace {

struct PostUBO {
    float threshold;
    float intensity;
    float pad[2];
};

struct BlurUBO {
    math::Vec2 direction;
    math::Vec2 pad;
};

rhi::ShaderModuleDesc makeGlslModule(const char* source, rhi::ShaderStage stage) {
    rhi::ShaderModuleDesc desc;
    desc.stage = stage;
    desc.bytecode = {reinterpret_cast<const uint8_t*>(source),
                     reinterpret_cast<const uint8_t*>(source) + std::strlen(source)};
    return desc;
}

rhi::PipelinePtr buildPostPipeline(rhi::IDevice& device, const char* frag) {
    auto vs = device.createShaderModule(makeGlslModule(shaders::kPostVertGlsl, rhi::ShaderStage::Vertex));
    auto fs = device.createShaderModule(makeGlslModule(frag, rhi::ShaderStage::Fragment));
    rhi::GraphicsPipelineDesc desc;
    desc.vertexShader = std::move(vs);
    desc.fragmentShader = std::move(fs);
    desc.depthTest = false;
    desc.depthWrite = false;
    return device.createGraphicsPipeline(desc);
}

} // namespace

PostProcessChain::PostProcessChain(rhi::IDevice& device, int width, int height)
    : m_device(device)
    , m_width(width)
    , m_height(height) {
    resize(width, height);

    if (device.backend() == rhi::BackendType::OpenGL) {
        m_extractPipeline = buildPostPipeline(device, shaders::kBloomExtractFragGlsl);
        m_blurPipeline = buildPostPipeline(device, shaders::kBloomBlurFragGlsl);
        m_compositePipeline = buildPostPipeline(device, shaders::kPostCompositeFragGlsl);
        m_postUbo = device.createBuffer({.size = sizeof(PostUBO), .usage = rhi::BufferUsage::Uniform});
        m_blurUbo = device.createBuffer({.size = sizeof(BlurUBO), .usage = rhi::BufferUsage::Uniform});
        GLuint vao = 0;
        glGenVertexArrays(1, &vao);
        m_fullscreenVao = vao;
        core::Log::info("PostProcessChain pronto — bloom");
    }
}

void PostProcessChain::resize(int width, int height) {
    m_width = width;
    m_height = height;

    m_sceneColor = m_device.createTexture({
        .width = static_cast<uint32_t>(width),
        .height = static_cast<uint32_t>(height),
        .format = rhi::Format::R8G8B8A8_UNORM,
        .usage = rhi::TextureUsage::RenderTarget | rhi::TextureUsage::Sampled,
    });
    m_sceneDepth = m_device.createTexture({
        .width = static_cast<uint32_t>(width),
        .height = static_cast<uint32_t>(height),
        .format = rhi::Format::D32_SFLOAT,
        .usage = rhi::TextureUsage::DepthStencil | rhi::TextureUsage::RenderTarget,
    });
    m_bloomA = m_device.createTexture({
        .width = static_cast<uint32_t>(width / 2),
        .height = static_cast<uint32_t>(height / 2),
        .format = rhi::Format::R8G8B8A8_UNORM,
        .usage = rhi::TextureUsage::RenderTarget | rhi::TextureUsage::Sampled,
    });
    m_bloomB = m_device.createTexture({
        .width = static_cast<uint32_t>(width / 2),
        .height = static_cast<uint32_t>(height / 2),
        .format = rhi::Format::R8G8B8A8_UNORM,
        .usage = rhi::TextureUsage::RenderTarget | rhi::TextureUsage::Sampled,
    });

#if ENGINE_BACKEND_OPENGL
    if (m_sceneFbo != 0) {
        GLuint fbo = static_cast<GLuint>(m_sceneFbo);
        glDeleteFramebuffers(1, &fbo);
    }
    if (m_bloomFbo != 0) {
        GLuint fbo = static_cast<GLuint>(m_bloomFbo);
        glDeleteFramebuffers(1, &fbo);
    }

    GLuint sceneFbo = 0;
    glGenFramebuffers(1, &sceneFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           static_cast<GLuint>(m_sceneColor->nativeHandle()), 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                           static_cast<GLuint>(m_sceneDepth->nativeHandle()), 0);
    GLuint bloomFbo = 0;
    glGenFramebuffers(1, &bloomFbo);
    m_sceneFbo = sceneFbo;
    m_bloomFbo = bloomFbo;
    if (m_sceneColor) {
        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(m_sceneColor->nativeHandle()));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    for (rhi::TexturePtr* bloomTex : {&m_bloomA, &m_bloomB}) {
        if (*bloomTex) {
            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>((*bloomTex)->nativeHandle()));
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glBindTexture(GL_TEXTURE_2D, 0);
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
#endif
}

void PostProcessChain::beginScene(const rhi::ClearColor& sky) {
#if ENGINE_BACKEND_OPENGL
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(m_sceneFbo));
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glViewport(0, 0, m_width, m_height);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glClearColor(sky.r, sky.g, sky.b, sky.a);
    glClearDepthf(1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
#else
    (void)sky;
#endif
}

void PostProcessChain::endScene() {
#if ENGINE_BACKEND_OPENGL
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
#endif
}

void PostProcessChain::apply(const PostSettings& settings) {
#if ENGINE_BACKEND_OPENGL
    if (!m_extractPipeline || !m_blurPipeline || !m_compositePipeline) return;

    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    auto& cmd = m_device.commandBuffer();
    const float bw = static_cast<float>(m_width / 2);
    const float bh = static_cast<float>(m_height / 2);

    glBindVertexArray(static_cast<GLuint>(m_fullscreenVao));
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);

    PostUBO extract{0.55f, 1.2f, {0, 0}};
    m_postUbo->upload(&extract, sizeof(extract));
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(m_bloomFbo));
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           static_cast<GLuint>(m_bloomA->nativeHandle()), 0);
    glViewport(0, 0, static_cast<GLsizei>(bw), static_cast<GLsizei>(bh));
    cmd.setViewport({0, 0, bw, bh});
    cmd.setPipeline(*m_extractPipeline);
    cmd.bindUniformBuffer(2, *m_postUbo);
    cmd.bindTexture(0, *m_sceneColor);
    cmd.draw(3, 0, 0);

    BlurUBO blurH{{1.0f / bw, 0.0f}, {0, 0}};
    m_blurUbo->upload(&blurH, sizeof(blurH));
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           static_cast<GLuint>(m_bloomB->nativeHandle()), 0);
    cmd.setPipeline(*m_blurPipeline);
    cmd.bindUniformBuffer(2, *m_blurUbo);
    cmd.bindTexture(0, *m_bloomA);
    cmd.draw(3, 0, 0);

    BlurUBO blurV{{0.0f, 1.0f / bh}, {0, 0}};
    m_blurUbo->upload(&blurV, sizeof(blurV));
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           static_cast<GLuint>(m_bloomA->nativeHandle()), 0);
    cmd.bindTexture(0, *m_bloomB);
    cmd.draw(3, 0, 0);

    for (int pass = 0; pass < 2; ++pass) {
        blurH = {{1.0f / bw, 0.0f}, {0, 0}};
        m_blurUbo->upload(&blurH, sizeof(blurH));
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                 static_cast<GLuint>(m_bloomB->nativeHandle()), 0);
        cmd.bindTexture(0, *m_bloomA);
        cmd.draw(3, 0, 0);

        blurV = {{0.0f, 1.0f / bh}, {0, 0}};
        m_blurUbo->upload(&blurV, sizeof(blurV));
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                             static_cast<GLuint>(m_bloomA->nativeHandle()), 0);
        cmd.bindTexture(0, *m_bloomB);
        cmd.draw(3, 0, 0);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDrawBuffer(GL_BACK);
    glReadBuffer(GL_BACK);
    glViewport(0, 0, m_width, m_height);
    cmd.setViewport({0, 0, static_cast<float>(m_width), static_cast<float>(m_height)});

    PostUBO composite{settings.exposure, settings.bloomIntensity, {0, 0}};
    m_postUbo->upload(&composite, sizeof(composite));
    cmd.setPipeline(*m_compositePipeline);
    cmd.bindUniformBuffer(2, *m_postUbo);
    cmd.bindTexture(0, *m_sceneColor);
    cmd.bindTexture(1, *m_bloomA);
    cmd.draw(3, 0, 0);

    glEnable(GL_DEPTH_TEST);
#else
    (void)settings;
#endif
}

} // namespace engine::render::passes
