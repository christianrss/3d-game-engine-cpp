#include "post_process.hpp"

namespace engine::render::passes {

PostProcessChain::PostProcessChain(rhi::IDevice& device) : m_device(device) {}

void PostProcessChain::apply(const PostSettings& settings) {
    (void)settings;
}

} // namespace engine::render::passes
