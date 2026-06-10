#pragma once

#include "engine/render/rhi/device.hpp"
#include "engine/render/rhi/pipeline.hpp"
#include "engine/render/rhi/texture.hpp"

namespace engine::render::passes {

struct PostSettings {
    float bloomIntensity = 0.4f;
    float exposure = 1.0f;
    bool motionBlur = false;
};

class PostProcessChain {
public:
    explicit PostProcessChain(rhi::IDevice& device, int width, int height);

    void resize(int width, int height);
    void beginScene(const rhi::ClearColor& sky);
    void endScene();
    void apply(const PostSettings& settings);

private:
    rhi::IDevice& m_device;
    rhi::TexturePtr m_sceneColor;
    rhi::TexturePtr m_sceneDepth;
    rhi::TexturePtr m_bloomA;
    rhi::TexturePtr m_bloomB;
    rhi::PipelinePtr m_extractPipeline;
    rhi::PipelinePtr m_blurPipeline;
    rhi::PipelinePtr m_compositePipeline;
    rhi::BufferPtr m_postUbo;
    rhi::BufferPtr m_blurUbo;
    int m_width;
    int m_height;
    uintptr_t m_sceneFbo = 0;
    uintptr_t m_bloomFbo = 0;
    uintptr_t m_fullscreenVao = 0;
};

} // namespace engine::render::passes
