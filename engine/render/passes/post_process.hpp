#pragma once

#include "engine/render/rhi/device.hpp"

namespace engine::render::passes {

struct PostSettings {
    float bloomIntensity = 0.4f;
    float exposure = 1.0f;
    bool motionBlur = false;
};

class PostProcessChain {
public:
    explicit PostProcessChain(rhi::IDevice& device);

    void apply(const PostSettings& settings);

private:
    rhi::IDevice& m_device;
};

} // namespace engine::render::passes
