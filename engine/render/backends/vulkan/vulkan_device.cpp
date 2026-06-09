#include "vulkan_device.hpp"

#include "engine/core/log.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <volk.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace engine::render::backends::vulkan {

namespace {

const std::vector<const char*> kValidationLayers = {"VK_LAYER_KHRONOS_validation"};
const std::vector<const char*> kDeviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

VkClearColorValue toVkClear(const rhi::ClearColor& c) {
    return {{c.r, c.g, c.b, c.a}};
}

bool checkValidationLayerSupport() {
    uint32_t count = 0;
    vkEnumerateInstanceLayerProperties(&count, nullptr);
    std::vector<VkLayerProperties> available(count);
    vkEnumerateInstanceLayerProperties(&count, available.data());

    for (const char* layer : kValidationLayers) {
        bool found = false;
        for (const auto& props : available) {
            if (std::strcmp(layer, props.layerName) == 0) {
                found = true;
                break;
            }
        }
        if (!found) {
            return false;
        }
    }
    return true;
}

std::vector<const char*> getRequiredExtensions(SDL_Window* window) {
    uint32_t sdlCount = 0;
    const char* const* sdlExtensions = SDL_Vulkan_GetInstanceExtensions(&sdlCount);
    if (!sdlExtensions) {
        throw std::runtime_error(SDL_GetError());
    }
    std::vector<const char*> extensions(sdlExtensions, sdlExtensions + sdlCount);
#ifndef NDEBUG
    if (checkValidationLayerSupport()) {
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }
#endif
    return extensions;
}

struct QueueFamilies {
    uint32_t graphics = UINT32_MAX;
    uint32_t present = UINT32_MAX;
};

QueueFamilies findQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface) {
    QueueFamilies families;
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
    std::vector<VkQueueFamilyProperties> props(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, props.data());

    for (uint32_t i = 0; i < count; ++i) {
        if (props[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            families.graphics = i;
        }
        VkBool32 presentSupport = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);
        if (presentSupport) {
            families.present = i;
        }
    }
    return families;
}

struct SwapchainSupport {
    VkSurfaceCapabilitiesKHR capabilities{};
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> presentModes;
};

SwapchainSupport querySwapchainSupport(VkPhysicalDevice device, VkSurfaceKHR surface) {
    SwapchainSupport support;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &support.capabilities);

    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);
    support.formats.resize(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, support.formats.data());

    uint32_t presentCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentCount, nullptr);
    support.presentModes.resize(presentCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentCount, support.presentModes.data());

    return support;
}

VkSurfaceFormatKHR chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
    for (const auto& format : formats) {
        if (format.format == VK_FORMAT_B8G8R8A8_SRGB && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return format;
        }
    }
    return formats.front();
}

VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR>& modes, bool vsync) {
    if (!vsync) {
        for (const auto mode : modes) {
            if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
                return mode;
            }
        }
    }
    return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR& caps, int width, int height) {
    if (caps.currentExtent.width != UINT32_MAX) {
        return caps.currentExtent;
    }
    VkExtent2D extent{
        static_cast<uint32_t>(width),
        static_cast<uint32_t>(height),
    };
    extent.width = std::clamp(extent.width, caps.minImageExtent.width, caps.maxImageExtent.width);
    extent.height = std::clamp(extent.height, caps.minImageExtent.height, caps.maxImageExtent.height);
    return extent;
}

class VulkanSwapchain final : public rhi::ISwapchain {
public:
    VulkanSwapchain(VkDevice device, VkSwapchainKHR swapchain, VkExtent2D extent)
        : m_device(device)
        , m_swapchain(swapchain)
        , m_extent(extent) {}

    [[nodiscard]] int width() const override { return static_cast<int>(m_extent.width); }
    [[nodiscard]] int height() const override { return static_cast<int>(m_extent.height); }

    void resize(int width, int height) override {
        m_extent.width = static_cast<uint32_t>(width);
        m_extent.height = static_cast<uint32_t>(height);
    }

    void acquireNextImage() override {}
    void present() override {}

private:
    VkDevice m_device;
    VkSwapchainKHR m_swapchain;
    VkExtent2D m_extent;
};

class VulkanCommandBuffer final : public rhi::ICommandBuffer {
public:
    void begin() override {}
    void end() override {}
    void beginRenderPass(const rhi::ClearColor&, const rhi::ClearDepth*) override {}
    void beginOverlayPass() override {}
    void endRenderPass() override {}
    void setViewport(const rhi::Viewport&) override {}
    void setPipeline(rhi::IPipeline&) override {}
    void setVertexBuffer(uint32_t, rhi::IBuffer&, std::size_t) override {}
    void setIndexBuffer(rhi::IBuffer&, std::size_t) override {}
    void bindUniformBuffer(uint32_t, rhi::IBuffer&) override {}
    void bindTexture(uint32_t, rhi::ITexture&) override {}
    void draw(uint32_t, uint32_t, uint32_t) override {}
    void drawIndexed(uint32_t, uint32_t, uint32_t) override {}
};

class VulkanBuffer final : public rhi::IBuffer {
public:
    VulkanBuffer(VkDevice device, VkBuffer buffer, VkDeviceMemory memory, std::size_t size)
        : m_device(device)
        , m_buffer(buffer)
        , m_memory(memory)
        , m_size(size) {}

    ~VulkanBuffer() override {
        if (m_buffer) vkDestroyBuffer(m_device, m_buffer, nullptr);
        if (m_memory) vkFreeMemory(m_device, m_memory, nullptr);
    }

    void upload(const void*, std::size_t, std::size_t) override {}
    [[nodiscard]] std::size_t size() const override { return m_size; }

private:
    VkDevice m_device;
    VkBuffer m_buffer;
    VkDeviceMemory m_memory;
    std::size_t m_size;
};

class VulkanTexture final : public rhi::ITexture {
public:
    VulkanTexture(VkDevice device, VkImage image, VkDeviceMemory memory,
                  uint32_t width, uint32_t height, rhi::Format format)
        : m_device(device)
        , m_image(image)
        , m_memory(memory)
        , m_width(width)
        , m_height(height)
        , m_format(format) {}

    ~VulkanTexture() override {
        if (m_image) vkDestroyImage(m_device, m_image, nullptr);
        if (m_memory) vkFreeMemory(m_device, m_memory, nullptr);
    }

    [[nodiscard]] uint32_t width() const override { return m_width; }
    [[nodiscard]] uint32_t height() const override { return m_height; }
    [[nodiscard]] rhi::Format format() const override { return m_format; }

private:
    VkDevice m_device;
    VkImage m_image;
    VkDeviceMemory m_memory;
    uint32_t m_width;
    uint32_t m_height;
    rhi::Format m_format;
};

class VulkanShaderModule final : public rhi::IShaderModule {
public:
    VulkanShaderModule(VkDevice device, VkShaderModule module, rhi::ShaderStage stage)
        : m_device(device)
        , m_module(module)
        , m_stage(stage) {}

    ~VulkanShaderModule() override {
        if (m_module) vkDestroyShaderModule(m_device, m_module, nullptr);
    }

    [[nodiscard]] rhi::ShaderStage stage() const override { return m_stage; }
    [[nodiscard]] VkShaderModule handle() const { return m_module; }

private:
    VkDevice m_device;
    VkShaderModule m_module;
    rhi::ShaderStage m_stage;
};

class VulkanPipeline final : public rhi::IPipeline {
public:
    explicit VulkanPipeline(VkPipeline pipeline, VkPipelineLayout layout, VkDevice device)
        : m_pipeline(pipeline)
        , m_layout(layout)
        , m_device(device) {}

    ~VulkanPipeline() {
        if (m_pipeline) vkDestroyPipeline(m_device, m_pipeline, nullptr);
        if (m_layout) vkDestroyPipelineLayout(m_device, m_layout, nullptr);
    }

    [[nodiscard]] VkPipeline handle() const { return m_pipeline; }
    [[nodiscard]] VkPipelineLayout layout() const { return m_layout; }

private:
    VkPipeline m_pipeline;
    VkPipelineLayout m_layout;
    VkDevice m_device;
};

uint32_t findMemoryType(VkPhysicalDevice physicalDevice, uint32_t typeFilter, VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProps);
    for (uint32_t i = 0; i < memProps.memoryTypeCount; ++i) {
        if ((typeFilter & (1u << i)) &&
            (memProps.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    throw std::runtime_error("Tipo de memória Vulkan não encontrado");
}

} // namespace

struct VulkanDevice::Impl {
    SDL_Window* window = nullptr;
    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat swapchainFormat = VK_FORMAT_B8G8R8A8_SRGB;
    VkExtent2D extent{1280, 720};
    std::vector<VkImage> swapchainImages;
    std::vector<VkImageView> swapchainImageViews;
    VkRenderPass renderPass = VK_NULL_HANDLE;
    std::vector<VkFramebuffer> framebuffers;
    VkCommandPool commandPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> commandBuffers;
    std::vector<VkSemaphore> imageAvailable;
    std::vector<VkSemaphore> renderFinished;
    std::vector<VkFence> inFlight;
    uint32_t currentFrame = 0;
    uint32_t imageIndex = 0;
    bool vsync = true;

    VulkanSwapchain swapchainWrapper{VK_NULL_HANDLE, VK_NULL_HANDLE, {1280, 720}};
    VulkanCommandBuffer commandBufferWrapper;
    rhi::ClearColor clearColor = rhi::backendIdentityColor(rhi::BackendType::Vulkan);
};

VulkanDevice::VulkanDevice(const rhi::DeviceDesc& desc) : m_impl(std::make_unique<Impl>()) {
    m_impl->window = static_cast<SDL_Window*>(desc.window);
    m_impl->extent = {static_cast<uint32_t>(desc.width), static_cast<uint32_t>(desc.height)};
    m_impl->vsync = desc.vsync;

    if (volkInitialize() != VK_SUCCESS) {
        throw std::runtime_error("volkInitialize falhou");
    }

    VkApplicationInfo appInfo{
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "Lunar Engine",
        .applicationVersion = VK_MAKE_VERSION(0, 1, 0),
        .pEngineName = "Lunar Engine",
        .engineVersion = VK_MAKE_VERSION(0, 1, 0),
        .apiVersion = VK_API_VERSION_1_3,
    };

    auto extensions = getRequiredExtensions(m_impl->window);
    VkInstanceCreateInfo instanceInfo{
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &appInfo,
        .enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
        .ppEnabledExtensionNames = extensions.data(),
    };

#ifndef NDEBUG
    if (checkValidationLayerSupport()) {
        instanceInfo.enabledLayerCount = static_cast<uint32_t>(kValidationLayers.size());
        instanceInfo.ppEnabledLayerNames = kValidationLayers.data();
    }
#endif

    if (vkCreateInstance(&instanceInfo, nullptr, &m_impl->instance) != VK_SUCCESS) {
        throw std::runtime_error("vkCreateInstance falhou");
    }
    volkLoadInstance(m_impl->instance);

    if (!SDL_Vulkan_CreateSurface(m_impl->window, m_impl->instance, nullptr, &m_impl->surface)) {
        throw std::runtime_error(SDL_GetError());
    }

    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(m_impl->instance, &deviceCount, nullptr);
    if (deviceCount == 0) {
        throw std::runtime_error("Nenhuma GPU Vulkan encontrada");
    }
    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(m_impl->instance, &deviceCount, devices.data());
    m_impl->physicalDevice = devices.front();

    const auto queueFamilies = findQueueFamilies(m_impl->physicalDevice, m_impl->surface);
    std::vector<VkDeviceQueueCreateInfo> queueInfos;
    std::array<float, 1> priority = {1.0f};
    for (uint32_t queueFamily : {queueFamilies.graphics, queueFamilies.present}) {
        VkDeviceQueueCreateInfo info{
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .queueFamilyIndex = queueFamily,
            .queueCount = 1,
            .pQueuePriorities = priority.data(),
        };
        queueInfos.push_back(info);
    }

    VkPhysicalDeviceFeatures features{};
    VkDeviceCreateInfo deviceInfo{};
    deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceInfo.queueCreateInfoCount = static_cast<uint32_t>(queueInfos.size());
    deviceInfo.pQueueCreateInfos = queueInfos.data();
    deviceInfo.pEnabledFeatures = &features;
    deviceInfo.enabledExtensionCount = static_cast<uint32_t>(kDeviceExtensions.size());
    deviceInfo.ppEnabledExtensionNames = kDeviceExtensions.data();

    if (vkCreateDevice(m_impl->physicalDevice, &deviceInfo, nullptr, &m_impl->device) != VK_SUCCESS) {
        throw std::runtime_error("vkCreateDevice falhou");
    }
    volkLoadDevice(m_impl->device);

    vkGetDeviceQueue(m_impl->device, queueFamilies.graphics, 0, &m_impl->graphicsQueue);
    vkGetDeviceQueue(m_impl->device, queueFamilies.present, 0, &m_impl->presentQueue);

    // Swapchain
    const auto support = querySwapchainSupport(m_impl->physicalDevice, m_impl->surface);
    const auto surfaceFormat = chooseSurfaceFormat(support.formats);
    const auto presentMode = choosePresentMode(support.presentModes, m_impl->vsync);
    m_impl->extent = chooseExtent(support.capabilities, desc.width, desc.height);
    const uint32_t imageCount = support.capabilities.minImageCount + 1;

    VkSwapchainCreateInfoKHR swapchainInfo{
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = m_impl->surface,
        .minImageCount = imageCount,
        .imageFormat = surfaceFormat.format,
        .imageColorSpace = surfaceFormat.colorSpace,
        .imageExtent = m_impl->extent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .preTransform = support.capabilities.currentTransform,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = presentMode,
        .clipped = VK_TRUE,
    };

    if (vkCreateSwapchainKHR(m_impl->device, &swapchainInfo, nullptr, &m_impl->swapchain) != VK_SUCCESS) {
        throw std::runtime_error("vkCreateSwapchainKHR falhou");
    }
    m_impl->swapchainFormat = surfaceFormat.format;

    uint32_t scImageCount = 0;
    vkGetSwapchainImagesKHR(m_impl->device, m_impl->swapchain, &scImageCount, nullptr);
    m_impl->swapchainImages.resize(scImageCount);
    vkGetSwapchainImagesKHR(m_impl->device, m_impl->swapchain, &scImageCount, m_impl->swapchainImages.data());

    m_impl->swapchainImageViews.resize(scImageCount);
    for (uint32_t i = 0; i < scImageCount; ++i) {
        VkImageViewCreateInfo viewInfo{
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = m_impl->swapchainImages[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = m_impl->swapchainFormat,
            .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1},
        };
        vkCreateImageView(m_impl->device, &viewInfo, nullptr, &m_impl->swapchainImageViews[i]);
    }

    VkAttachmentDescription colorAttachment{
        .format = m_impl->swapchainFormat,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
    };

    VkAttachmentReference colorRef{.attachment = 0, .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};

    VkSubpassDescription subpass{
        .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
        .colorAttachmentCount = 1,
        .pColorAttachments = &colorRef,
    };

    VkRenderPassCreateInfo renderPassInfo{
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments = &colorAttachment,
        .subpassCount = 1,
        .pSubpasses = &subpass,
    };
    vkCreateRenderPass(m_impl->device, &renderPassInfo, nullptr, &m_impl->renderPass);

    m_impl->framebuffers.resize(scImageCount);
    for (uint32_t i = 0; i < scImageCount; ++i) {
        VkFramebufferCreateInfo fbInfo{
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
            .renderPass = m_impl->renderPass,
            .attachmentCount = 1,
            .pAttachments = &m_impl->swapchainImageViews[i],
            .width = m_impl->extent.width,
            .height = m_impl->extent.height,
            .layers = 1,
        };
        vkCreateFramebuffer(m_impl->device, &fbInfo, nullptr, &m_impl->framebuffers[i]);
    }

    VkCommandPoolCreateInfo poolInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = queueFamilies.graphics,
    };
    vkCreateCommandPool(m_impl->device, &poolInfo, nullptr, &m_impl->commandPool);

    m_impl->commandBuffers.resize(scImageCount);
    VkCommandBufferAllocateInfo allocInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = m_impl->commandPool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = scImageCount,
    };
    vkAllocateCommandBuffers(m_impl->device, &allocInfo, m_impl->commandBuffers.data());

    constexpr uint32_t maxFrames = 2;
    m_impl->imageAvailable.resize(maxFrames);
    m_impl->renderFinished.resize(maxFrames);
    m_impl->inFlight.resize(maxFrames);

    VkSemaphoreCreateInfo semInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkFenceCreateInfo fenceInfo{.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .flags = VK_FENCE_CREATE_SIGNALED_BIT};
    for (uint32_t i = 0; i < maxFrames; ++i) {
        vkCreateSemaphore(m_impl->device, &semInfo, nullptr, &m_impl->imageAvailable[i]);
        vkCreateSemaphore(m_impl->device, &semInfo, nullptr, &m_impl->renderFinished[i]);
        vkCreateFence(m_impl->device, &fenceInfo, nullptr, &m_impl->inFlight[i]);
    }

    m_impl->swapchainWrapper = VulkanSwapchain(m_impl->device, m_impl->swapchain, m_impl->extent);

    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(m_impl->physicalDevice, &props);
    core::Log::info("Vulkan — {}", props.deviceName);
}

VulkanDevice::~VulkanDevice() {
    if (!m_impl->device) return;
    vkDeviceWaitIdle(m_impl->device);

    for (auto fence : m_impl->inFlight) vkDestroyFence(m_impl->device, fence, nullptr);
    for (auto sem : m_impl->renderFinished) vkDestroySemaphore(m_impl->device, sem, nullptr);
    for (auto sem : m_impl->imageAvailable) vkDestroySemaphore(m_impl->device, sem, nullptr);

    if (m_impl->commandPool) vkDestroyCommandPool(m_impl->device, m_impl->commandPool, nullptr);
    for (auto fb : m_impl->framebuffers) vkDestroyFramebuffer(m_impl->device, fb, nullptr);
    if (m_impl->renderPass) vkDestroyRenderPass(m_impl->device, m_impl->renderPass, nullptr);
    for (auto view : m_impl->swapchainImageViews) vkDestroyImageView(m_impl->device, view, nullptr);
    if (m_impl->swapchain) vkDestroySwapchainKHR(m_impl->device, m_impl->swapchain, nullptr);
    if (m_impl->device) vkDestroyDevice(m_impl->device, nullptr);
    if (m_impl->surface) vkDestroySurfaceKHR(m_impl->instance, m_impl->surface, nullptr);
    if (m_impl->instance) vkDestroyInstance(m_impl->instance, nullptr);
}

void VulkanDevice::resize(int width, int height) {
    m_impl->swapchainWrapper.resize(width, height);
    m_impl->extent = {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
}

void VulkanDevice::beginFrame() {
    vkWaitForFences(m_impl->device, 1, &m_impl->inFlight[m_impl->currentFrame], VK_TRUE, UINT64_MAX);
    vkAcquireNextImageKHR(m_impl->device, m_impl->swapchain, UINT64_MAX,
                          m_impl->imageAvailable[m_impl->currentFrame], VK_NULL_HANDLE, &m_impl->imageIndex);
    vkResetFences(m_impl->device, 1, &m_impl->inFlight[m_impl->currentFrame]);
}

void VulkanDevice::endFrame() {}

void VulkanDevice::clear(const rhi::ClearColor& color) {
    m_impl->clearColor = color;
    VkCommandBuffer cmd = m_impl->commandBuffers[m_impl->imageIndex];
    vkResetCommandBuffer(cmd, 0);

    VkCommandBufferBeginInfo beginInfo{.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cmd, &beginInfo);

    VkClearValue clearValue{.color = toVkClear(color)};
    VkRenderPassBeginInfo rpInfo{
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = m_impl->renderPass,
        .framebuffer = m_impl->framebuffers[m_impl->imageIndex],
        .renderArea = {{0, 0}, m_impl->extent},
        .clearValueCount = 1,
        .pClearValues = &clearValue,
    };
    vkCmdBeginRenderPass(cmd, &rpInfo, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdEndRenderPass(cmd);
    vkEndCommandBuffer(cmd);
}

void VulkanDevice::present() {
    VkCommandBuffer cmd = m_impl->commandBuffers[m_impl->imageIndex];
    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

    VkSubmitInfo submit{
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &m_impl->imageAvailable[m_impl->currentFrame],
        .pWaitDstStageMask = &waitStage,
        .commandBufferCount = 1,
        .pCommandBuffers = &cmd,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = &m_impl->renderFinished[m_impl->currentFrame],
    };
    vkQueueSubmit(m_impl->graphicsQueue, 1, &submit, m_impl->inFlight[m_impl->currentFrame]);

    VkPresentInfoKHR presentInfo{
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &m_impl->renderFinished[m_impl->currentFrame],
        .swapchainCount = 1,
        .pSwapchains = &m_impl->swapchain,
        .pImageIndices = &m_impl->imageIndex,
    };
    vkQueuePresentKHR(m_impl->presentQueue, &presentInfo);
    m_impl->currentFrame = (m_impl->currentFrame + 1) % static_cast<uint32_t>(m_impl->inFlight.size());
}

rhi::BufferPtr VulkanDevice::createBuffer(const rhi::BufferDesc& desc) {
    VkBufferCreateInfo bufferInfo{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = desc.size,
        .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    VkBuffer buffer = VK_NULL_HANDLE;
    vkCreateBuffer(m_impl->device, &bufferInfo, nullptr, &buffer);

    VkMemoryRequirements memReq;
    vkGetBufferMemoryRequirements(m_impl->device, buffer, &memReq);
    VkMemoryAllocateInfo allocInfo{
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = memReq.size,
        .memoryTypeIndex = findMemoryType(m_impl->physicalDevice, memReq.memoryTypeBits,
                                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT),
    };
    VkDeviceMemory memory = VK_NULL_HANDLE;
    vkAllocateMemory(m_impl->device, &allocInfo, nullptr, &memory);
    vkBindBufferMemory(m_impl->device, buffer, memory, 0);

    if (desc.initialData) {
        void* mapped = nullptr;
        vkMapMemory(m_impl->device, memory, 0, desc.size, 0, &mapped);
        std::memcpy(mapped, desc.initialData, desc.size);
        vkUnmapMemory(m_impl->device, memory);
    }

    return std::make_unique<VulkanBuffer>(m_impl->device, buffer, memory, desc.size);
}

rhi::TexturePtr VulkanDevice::createTexture(const rhi::TextureDesc& desc) {
    VkImageCreateInfo imageInfo{
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = VK_FORMAT_R8G8B8A8_UNORM,
        .extent = {desc.width, desc.height, 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VkImage image = VK_NULL_HANDLE;
    vkCreateImage(m_impl->device, &imageInfo, nullptr, &image);

    VkMemoryRequirements memReq;
    vkGetImageMemoryRequirements(m_impl->device, image, &memReq);
    VkMemoryAllocateInfo allocInfo{
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = memReq.size,
        .memoryTypeIndex = findMemoryType(m_impl->physicalDevice, memReq.memoryTypeBits,
                                          VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT),
    };
    VkDeviceMemory memory = VK_NULL_HANDLE;
    vkAllocateMemory(m_impl->device, &allocInfo, nullptr, &memory);
    vkBindImageMemory(m_impl->device, image, memory, 0);

    return std::make_unique<VulkanTexture>(m_impl->device, image, memory, desc.width, desc.height, desc.format);
}

rhi::ShaderModulePtr VulkanDevice::createShaderModule(const rhi::ShaderModuleDesc& desc) {
    VkShaderModuleCreateInfo info{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = desc.bytecode.size(),
        .pCode = reinterpret_cast<const uint32_t*>(desc.bytecode.data()),
    };
    VkShaderModule module = VK_NULL_HANDLE;
    if (vkCreateShaderModule(m_impl->device, &info, nullptr, &module) != VK_SUCCESS) {
        throw std::runtime_error("vkCreateShaderModule falhou");
    }
    return std::make_unique<VulkanShaderModule>(m_impl->device, module, desc.stage);
}

rhi::PipelinePtr VulkanDevice::createGraphicsPipeline(const rhi::GraphicsPipelineDesc& desc) {
    const auto* vs = dynamic_cast<const VulkanShaderModule*>(desc.vertexShader.get());
    const auto* fs = dynamic_cast<const VulkanShaderModule*>(desc.fragmentShader.get());
    if (!vs || !fs) {
        throw std::runtime_error("Shaders Vulkan inválidos");
    }

    VkPipelineShaderStageCreateInfo stages[] = {
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = vs->handle(),
            .pName = desc.vertexShader ? "main" : "main",
        },
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module = fs->handle(),
            .pName = "main",
        },
    };

    VkPipelineVertexInputStateCreateInfo vertexInput{.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo inputAssembly{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
    };

    VkViewport viewport{0, 0, static_cast<float>(m_impl->extent.width), static_cast<float>(m_impl->extent.height), 0, 1};
    VkRect2D scissor{{0, 0}, m_impl->extent};
    VkPipelineViewportStateCreateInfo viewportState{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .pViewports = &viewport,
        .scissorCount = 1,
        .pScissors = &scissor,
    };

    VkPipelineRasterizationStateCreateInfo raster{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = VK_CULL_MODE_BACK_BIT,
        .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .lineWidth = 1.0f,
    };

    VkPipelineMultisampleStateCreateInfo msaa{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
    };

    VkPipelineColorBlendAttachmentState blendAttachment{.colorWriteMask = 0xF};
    VkPipelineColorBlendStateCreateInfo blend{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments = &blendAttachment,
    };

    VkPipelineLayoutCreateInfo layoutInfo{.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    VkPipelineLayout layout = VK_NULL_HANDLE;
    vkCreatePipelineLayout(m_impl->device, &layoutInfo, nullptr, &layout);

    VkGraphicsPipelineCreateInfo pipelineInfo{
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = 2,
        .pStages = stages,
        .pVertexInputState = &vertexInput,
        .pInputAssemblyState = &inputAssembly,
        .pViewportState = &viewportState,
        .pRasterizationState = &raster,
        .pMultisampleState = &msaa,
        .pColorBlendState = &blend,
        .layout = layout,
        .renderPass = m_impl->renderPass,
    };

    VkPipeline pipeline = VK_NULL_HANDLE;
    if (vkCreateGraphicsPipelines(m_impl->device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline) != VK_SUCCESS) {
        throw std::runtime_error("vkCreateGraphicsPipelines falhou");
    }

    return std::make_unique<VulkanPipeline>(pipeline, layout, m_impl->device);
}

rhi::ICommandBuffer& VulkanDevice::commandBuffer() {
    return m_impl->commandBufferWrapper;
}

rhi::ISwapchain& VulkanDevice::swapchain() {
    return m_impl->swapchainWrapper;
}

} // namespace engine::render::backends::vulkan
