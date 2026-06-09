#pragma once

#include "engine/render/rhi/device.hpp"

namespace engine::render::backends::vulkan {

class VulkanDevice final : public rhi::IDevice {
public:
    explicit VulkanDevice(const rhi::DeviceDesc& desc);
    ~VulkanDevice() override;

    [[nodiscard]] rhi::BackendType backend() const override { return rhi::BackendType::Vulkan; }
    [[nodiscard]] const char* backendName() const override { return "Vulkan 1.3"; }

    void resize(int width, int height) override;
    void beginFrame() override;
    void endFrame() override;
    void clear(const rhi::ClearColor& color) override;
    void present() override;

    rhi::BufferPtr createBuffer(const rhi::BufferDesc& desc) override;
    rhi::TexturePtr createTexture(const rhi::TextureDesc& desc) override;
    rhi::ShaderModulePtr createShaderModule(const rhi::ShaderModuleDesc& desc) override;
    rhi::PipelinePtr createGraphicsPipeline(const rhi::GraphicsPipelineDesc& desc) override;

    rhi::ICommandBuffer& commandBuffer() override;
    rhi::ISwapchain& swapchain() override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace engine::render::backends::vulkan
