#include "opengl_device.hpp"

#include "engine/core/log.hpp"

#include <SDL3/SDL.h>
#include <glad/glad.h>

#include <stdexcept>

namespace engine::render::backends::opengl {

namespace {

class OpenGLSwapchain final : public rhi::ISwapchain {
public:
    OpenGLSwapchain(SDL_Window* window, int width, int height)
        : m_window(window)
        , m_width(width)
        , m_height(height) {}

    [[nodiscard]] int width() const override { return m_width; }
    [[nodiscard]] int height() const override { return m_height; }

    void resize(int width, int height) override {
        m_width = width;
        m_height = height;
    }

    void acquireNextImage() override {}
    void present() override {
        SDL_GL_SwapWindow(m_window);
    }

private:
    SDL_Window* m_window;
    int m_width;
    int m_height;
};

class OpenGLBuffer final : public rhi::IBuffer {
public:
    explicit OpenGLBuffer(const rhi::BufferDesc& desc) {
        const bool isIndex = (static_cast<uint32_t>(desc.usage) & static_cast<uint32_t>(rhi::BufferUsage::Index)) != 0;
        m_target = isIndex ? GL_ELEMENT_ARRAY_BUFFER : GL_ARRAY_BUFFER;
        glGenBuffers(1, &m_id);
        glBindBuffer(m_target, m_id);
        glBufferData(m_target, static_cast<GLsizeiptr>(desc.size),
                     desc.initialData, GL_STATIC_DRAW);
        glBindBuffer(m_target, 0);
        m_size = desc.size;
    }

    ~OpenGLBuffer() override {
        if (m_id) {
            glDeleteBuffers(1, &m_id);
        }
    }

    void upload(const void* data, std::size_t size, std::size_t offset) override {
        glBindBuffer(m_target, m_id);
        glBufferSubData(m_target, static_cast<GLintptr>(offset),
                        static_cast<GLsizeiptr>(size), data);
        glBindBuffer(m_target, 0);
    }

    [[nodiscard]] std::size_t size() const override { return m_size; }
    [[nodiscard]] GLuint id() const { return m_id; }

private:
    GLuint m_id = 0;
    GLenum m_target = GL_ARRAY_BUFFER;
    std::size_t m_size = 0;
};

struct PipelineState {
    GLuint program = 0;
};

class OpenGLPipeline final : public rhi::IPipeline {
public:
    explicit OpenGLPipeline(PipelineState state) : m_state(state) {}
    [[nodiscard]] GLuint program() const { return m_state.program; }

private:
    PipelineState m_state;
};

class OpenGLTexture final : public rhi::ITexture {
public:
    explicit OpenGLTexture(const rhi::TextureDesc& desc)
        : m_width(desc.width)
        , m_height(desc.height)
        , m_format(desc.format) {
        glGenTextures(1, &m_id);
        glBindTexture(GL_TEXTURE_2D, m_id);

        if (desc.format == rhi::Format::D32_SFLOAT) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F,
                         static_cast<GLsizei>(desc.width), static_cast<GLsizei>(desc.height),
                         0, GL_DEPTH_COMPONENT, GL_FLOAT, desc.initialData);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        } else {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(desc.width),
                         static_cast<GLsizei>(desc.height), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                         desc.initialData);
            if (desc.initialData) {
                glGenerateMipmap(GL_TEXTURE_2D);
            }
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                            desc.initialData ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        }
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    ~OpenGLTexture() override {
        if (m_id) {
            glDeleteTextures(1, &m_id);
        }
    }

    [[nodiscard]] uint32_t width() const override { return m_width; }
    [[nodiscard]] uint32_t height() const override { return m_height; }
    [[nodiscard]] rhi::Format format() const override { return m_format; }
    [[nodiscard]] uintptr_t nativeHandle() const override { return static_cast<uintptr_t>(m_id); }
    [[nodiscard]] GLuint id() const { return m_id; }

private:
    GLuint m_id = 0;
    uint32_t m_width;
    uint32_t m_height;
    rhi::Format m_format;
};

class OpenGLCommandBuffer final : public rhi::ICommandBuffer {
public:
    void begin() override {}
    void end() override {}

    void beginRenderPass(const rhi::ClearColor& color, const rhi::ClearDepth* depth) override {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glClearColor(color.r, color.g, color.b, color.a);
        if (depth) {
            glClearDepthf(depth->depth);
        } else {
            glClearDepthf(1.0f);
        }
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void beginOverlayPass() override {
        glClearDepthf(1.0f);
        glClear(GL_DEPTH_BUFFER_BIT);
    }

    void endRenderPass() override {}

    void setViewport(const rhi::Viewport& vp) override {
        glViewport(static_cast<GLint>(vp.x), static_cast<GLint>(vp.y),
                   static_cast<GLsizei>(vp.width), static_cast<GLsizei>(vp.height));
    }

    void setPipeline(rhi::IPipeline& pipeline) override {
        m_pipeline = static_cast<OpenGLPipeline*>(&pipeline);
        glUseProgram(m_pipeline->program());
    }

    void setVertexBuffer(uint32_t binding, rhi::IBuffer& buffer, std::size_t) override {
        const auto* glBuffer = static_cast<OpenGLBuffer*>(&buffer);
        if (!glBuffer) return;
        if (!m_vao) glGenVertexArrays(1, &m_vao);
        glBindVertexArray(m_vao);
        glBindBuffer(GL_ARRAY_BUFFER, glBuffer->id());
        if (m_pipeline) {
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 8, reinterpret_cast<void*>(0));
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 8, reinterpret_cast<void*>(sizeof(float) * 3));
            glEnableVertexAttribArray(2);
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 8, reinterpret_cast<void*>(sizeof(float) * 6));
        }
        (void)binding;
    }

    void setIndexBuffer(rhi::IBuffer& buffer, std::size_t) override {
        const auto* glBuffer = static_cast<OpenGLBuffer*>(&buffer);
        if (glBuffer) {
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, glBuffer->id());
        }
    }

    void bindUniformBuffer(uint32_t binding, rhi::IBuffer& buffer) override {
        const auto* glBuffer = static_cast<OpenGLBuffer*>(&buffer);
        if (glBuffer) {
            glBindBufferBase(GL_UNIFORM_BUFFER, binding, glBuffer->id());
        }
    }

    void bindTexture(uint32_t binding, rhi::ITexture& texture) override {
        const auto* glTexture = static_cast<OpenGLTexture*>(&texture);
        if (!glTexture) return;
        glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(binding));
        glBindTexture(GL_TEXTURE_2D, glTexture->id());
    }

    void draw(uint32_t vertexCount, uint32_t, uint32_t) override {
        if (m_pipeline) {
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertexCount));
        }
    }

    void drawIndexed(uint32_t indexCount, uint32_t, uint32_t) override {
        if (m_pipeline) {
            glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indexCount), GL_UNSIGNED_INT, nullptr);
        }
    }

private:
    OpenGLPipeline* m_pipeline = nullptr;
    GLuint m_vao = 0;
};

class OpenGLShaderModule final : public rhi::IShaderModule {
public:
    OpenGLShaderModule(rhi::ShaderStage stage, GLuint shader)
        : m_stage(stage)
        , m_shader(shader) {}

    ~OpenGLShaderModule() override {
        if (m_shader) {
            glDeleteShader(m_shader);
        }
    }

    [[nodiscard]] rhi::ShaderStage stage() const override { return m_stage; }
    [[nodiscard]] GLuint shader() const { return m_shader; }

private:
    rhi::ShaderStage m_stage;
    GLuint m_shader;
};

GLuint compileShader(GLenum type, const char* source) {
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error(log);
    }
    return shader;
}

} // namespace

struct OpenGLDevice::Impl {
    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;
    OpenGLSwapchain swapchain{nullptr, 0, 0};
    OpenGLCommandBuffer commandBuffer;
    rhi::ClearColor clearColor = rhi::backendIdentityColor(rhi::BackendType::OpenGL);
};

OpenGLDevice::OpenGLDevice(const rhi::DeviceDesc& desc) : m_impl(std::make_unique<Impl>()) {
    m_impl->window = static_cast<SDL_Window*>(desc.window);

    m_impl->context = SDL_GL_CreateContext(m_impl->window);
    if (!m_impl->context) {
        throw std::runtime_error(SDL_GetError());
    }

    SDL_GL_SetSwapInterval(desc.vsync ? 1 : 0);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress))) {
        throw std::runtime_error("Falha ao carregar GLAD");
    }

    m_impl->swapchain = OpenGLSwapchain(m_impl->window, desc.width, desc.height);
    glEnable(GL_DEPTH_TEST);

    core::Log::info("OpenGL {}.{} — {}", GLVersion.major, GLVersion.minor, reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
}

OpenGLDevice::~OpenGLDevice() {
    if (m_impl->context) {
        SDL_GL_DestroyContext(m_impl->context);
    }
}

void OpenGLDevice::resize(int width, int height) {
    m_impl->swapchain.resize(width, height);
}

void OpenGLDevice::beginFrame() {
    m_impl->commandBuffer.begin();
}

void OpenGLDevice::endFrame() {
    m_impl->commandBuffer.end();
}

void OpenGLDevice::clear(const rhi::ClearColor& color) {
    m_impl->clearColor = color;
    const int w = m_impl->swapchain.width();
    const int h = m_impl->swapchain.height();
    m_impl->commandBuffer.setViewport({0, 0, static_cast<float>(w), static_cast<float>(h)});
    rhi::ClearDepth depth{};
    m_impl->commandBuffer.beginRenderPass(color, &depth);
    m_impl->commandBuffer.endRenderPass();
}

void OpenGLDevice::present() {
    m_impl->swapchain.present();
}

rhi::BufferPtr OpenGLDevice::createBuffer(const rhi::BufferDesc& desc) {
    return std::make_unique<OpenGLBuffer>(desc);
}

rhi::TexturePtr OpenGLDevice::createTexture(const rhi::TextureDesc& desc) {
    return std::make_unique<OpenGLTexture>(desc);
}

rhi::ShaderModulePtr OpenGLDevice::createShaderModule(const rhi::ShaderModuleDesc& desc) {
    const char* source = reinterpret_cast<const char*>(desc.bytecode.data());
    const GLenum glType = desc.stage == rhi::ShaderStage::Vertex ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER;
    return std::make_unique<OpenGLShaderModule>(desc.stage, compileShader(glType, source));
}

rhi::PipelinePtr OpenGLDevice::createGraphicsPipeline(const rhi::GraphicsPipelineDesc& desc) {
    const auto* vs = static_cast<const OpenGLShaderModule*>(desc.vertexShader.get());
    const auto* fs = static_cast<const OpenGLShaderModule*>(desc.fragmentShader.get());
    if (!vs || !fs) {
        throw std::runtime_error("Shaders OpenGL inválidos");
    }

    const GLuint program = glCreateProgram();
    glAttachShader(program, vs->shader());
    glAttachShader(program, fs->shader());
    for (const auto& [location, name] : desc.fragmentOutputs) {
        glBindFragDataLocation(program, static_cast<GLuint>(location), name.c_str());
    }
    glLinkProgram(program);

    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        glDeleteProgram(program);
        throw std::runtime_error(log);
    }

    const GLuint frameBlock = glGetUniformBlockIndex(program, "FrameUBO");
    if (frameBlock != GL_INVALID_INDEX) {
        glUniformBlockBinding(program, frameBlock, 0);
    }
    const GLuint materialBlock = glGetUniformBlockIndex(program, "MaterialUBO");
    if (materialBlock != GL_INVALID_INDEX) {
        glUniformBlockBinding(program, materialBlock, 1);
    }
    const GLuint shadowBlock = glGetUniformBlockIndex(program, "ShadowUBO");
    if (shadowBlock != GL_INVALID_INDEX) {
        glUniformBlockBinding(program, shadowBlock, 7);
    }
    const GLuint skyBlock = glGetUniformBlockIndex(program, "SkyUBO");
    if (skyBlock != GL_INVALID_INDEX) {
        glUniformBlockBinding(program, skyBlock, 1);
    }
    const GLuint postBlock = glGetUniformBlockIndex(program, "PostUBO");
    if (postBlock != GL_INVALID_INDEX) {
        glUniformBlockBinding(program, postBlock, 2);
    }
    const GLuint blurBlock = glGetUniformBlockIndex(program, "BlurUBO");
    if (blurBlock != GL_INVALID_INDEX) {
        glUniformBlockBinding(program, blurBlock, 2);
    }
    const GLuint lightBlock = glGetUniformBlockIndex(program, "LightUBO");
    if (lightBlock != GL_INVALID_INDEX) {
        glUniformBlockBinding(program, lightBlock, 0);
    }

    return std::make_unique<OpenGLPipeline>(PipelineState{program});
}

rhi::ICommandBuffer& OpenGLDevice::commandBuffer() {
    return m_impl->commandBuffer;
}

rhi::ISwapchain& OpenGLDevice::swapchain() {
    return m_impl->swapchain;
}

} // namespace engine::render::backends::opengl
