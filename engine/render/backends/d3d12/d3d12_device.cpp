#include "d3d12_device.hpp"

#include "engine/core/log.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_video.h>

#include <d3d12.h>
#include <d3dcompiler.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <array>
#include <cstring>
#include <stdexcept>
#include <vector>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

namespace engine::render::backends::d3d12 {

namespace {

void throwIfFailed(HRESULT hr, const char* message) {
    if (FAILED(hr)) {
        throw std::runtime_error(message);
    }
}

HWND getHwndFromSdl(SDL_Window* window) {
    SDL_PropertiesID props = SDL_GetWindowProperties(window);
    void* hwnd = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
    if (!hwnd) {
        throw std::runtime_error("HWND não disponível na janela SDL");
    }
    return static_cast<HWND>(hwnd);
}

class D3D12Swapchain final : public rhi::ISwapchain {
public:
    D3D12Swapchain(int width, int height) : m_width(width), m_height(height) {}
    [[nodiscard]] int width() const override { return m_width; }
    [[nodiscard]] int height() const override { return m_height; }
    void resize(int width, int height) override { m_width = width; m_height = height; }
    void acquireNextImage() override {}
    void present() override {}

private:
    int m_width;
    int m_height;
};

class D3D12CommandBuffer final : public rhi::ICommandBuffer {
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

class D3D12Buffer final : public rhi::IBuffer {
public:
    D3D12Buffer(Microsoft::WRL::ComPtr<ID3D12Resource> resource, std::size_t size)
        : m_resource(std::move(resource))
        , m_size(size) {}

    void upload(const void*, std::size_t, std::size_t) override {}
    [[nodiscard]] std::size_t size() const override { return m_size; }
    [[nodiscard]] ID3D12Resource* resource() const { return m_resource.Get(); }

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> m_resource;
    std::size_t m_size;
};

class D3D12Texture final : public rhi::ITexture {
public:
    D3D12Texture(Microsoft::WRL::ComPtr<ID3D12Resource> resource,
                 uint32_t width, uint32_t height, rhi::Format format)
        : m_resource(std::move(resource))
        , m_width(width)
        , m_height(height)
        , m_format(format) {}

    [[nodiscard]] uint32_t width() const override { return m_width; }
    [[nodiscard]] uint32_t height() const override { return m_height; }
    [[nodiscard]] rhi::Format format() const override { return m_format; }
    [[nodiscard]] ID3D12Resource* resource() const { return m_resource.Get(); }

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> m_resource;
    uint32_t m_width;
    uint32_t m_height;
    rhi::Format m_format;
};

class D3D12ShaderModule final : public rhi::IShaderModule {
public:
    D3D12ShaderModule(rhi::ShaderStage stage, Microsoft::WRL::ComPtr<ID3DBlob> blob)
        : m_stage(stage)
        , m_blob(std::move(blob)) {}

    [[nodiscard]] rhi::ShaderStage stage() const override { return m_stage; }
    [[nodiscard]] ID3DBlob* blob() const { return m_blob.Get(); }

private:
    rhi::ShaderStage m_stage;
    Microsoft::WRL::ComPtr<ID3DBlob> m_blob;
};

class D3D12Pipeline final : public rhi::IPipeline {
public:
    D3D12Pipeline(Microsoft::WRL::ComPtr<ID3D12PipelineState> pso,
                  Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSig)
        : m_pso(std::move(pso))
        , m_rootSig(std::move(rootSig)) {}

    [[nodiscard]] ID3D12PipelineState* pso() const { return m_pso.Get(); }
    [[nodiscard]] ID3D12RootSignature* rootSignature() const { return m_rootSig.Get(); }

private:
    Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pso;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSig;
};

} // namespace

struct D3D12Device::Impl {
    SDL_Window* window = nullptr;
    HWND hwnd = nullptr;
    Microsoft::WRL::ComPtr<IDXGIFactory6> factory;
    Microsoft::WRL::ComPtr<IDXGISwapChain4> swapchain;
    Microsoft::WRL::ComPtr<ID3D12Device> device;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvHeap;
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList;
    Microsoft::WRL::ComPtr<ID3D12Fence> fence;
    HANDLE fenceEvent = nullptr;
    uint64_t fenceValue = 0;
    uint32_t frameIndex = 0;
    uint32_t rtvDescriptorSize = 0;
    static constexpr uint32_t frameCount = 2;
    std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, frameCount> renderTargets;
    D3D12Swapchain swapchainWrapper{1280, 720};
    D3D12CommandBuffer commandBufferWrapper;
    rhi::ClearColor clearColor = rhi::backendIdentityColor(rhi::BackendType::D3D12);
    bool vsync = true;
};

D3D12Device::D3D12Device(const rhi::DeviceDesc& desc) : m_impl(std::make_unique<Impl>()) {
    m_impl->window = static_cast<SDL_Window*>(desc.window);
    m_impl->hwnd = getHwndFromSdl(m_impl->window);
    m_impl->vsync = desc.vsync;
    m_impl->swapchainWrapper = D3D12Swapchain(desc.width, desc.height);

    UINT dxgiFlags = 0;
#ifndef NDEBUG
    dxgiFlags |= DXGI_CREATE_FACTORY_DEBUG;
#endif
    throwIfFailed(CreateDXGIFactory2(dxgiFlags, IID_PPV_ARGS(&m_impl->factory)), "CreateDXGIFactory2");

    Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
    for (UINT i = 0; m_impl->factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i) {
        DXGI_ADAPTER_DESC1 descAdapter;
        adapter->GetDesc1(&descAdapter);
        if (descAdapter.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;
        if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&m_impl->device)))) {
            break;
        }
    }
    if (!m_impl->device) {
        throwIfFailed(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&m_impl->device)),
                      "D3D12CreateDevice");
    }

    D3D12_COMMAND_QUEUE_DESC queueDesc{
        .Type = D3D12_COMMAND_LIST_TYPE_DIRECT,
    };
    throwIfFailed(m_impl->device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_impl->queue)),
                  "CreateCommandQueue");

    DXGI_SWAP_CHAIN_DESC1 scDesc{
        .Width = static_cast<UINT>(desc.width),
        .Height = static_cast<UINT>(desc.height),
        .Format = DXGI_FORMAT_R8G8B8A8_UNORM,
        .SampleDesc = {1, 0},
        .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT,
        .BufferCount = Impl::frameCount,
        .SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD,
    };

    Microsoft::WRL::ComPtr<IDXGISwapChain1> swapchain1;
    throwIfFailed(m_impl->factory->CreateSwapChainForHwnd(
                      m_impl->queue.Get(), m_impl->hwnd, &scDesc, nullptr, nullptr, &swapchain1),
                  "CreateSwapChainForHwnd");
    throwIfFailed(swapchain1.As(&m_impl->swapchain), "SwapChain4");
    m_impl->factory->MakeWindowAssociation(m_impl->hwnd, DXGI_MWA_NO_ALT_ENTER);

    D3D12_DESCRIPTOR_HEAP_DESC rtvDesc{
        .Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV,
        .NumDescriptors = Impl::frameCount,
    };
    throwIfFailed(m_impl->device->CreateDescriptorHeap(&rtvDesc, IID_PPV_ARGS(&m_impl->rtvHeap)),
                  "CreateDescriptorHeap RTV");
    m_impl->rtvDescriptorSize = m_impl->device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = m_impl->rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (uint32_t i = 0; i < Impl::frameCount; ++i) {
        throwIfFailed(m_impl->swapchain->GetBuffer(i, IID_PPV_ARGS(&m_impl->renderTargets[i])),
                      "GetBuffer");
        m_impl->device->CreateRenderTargetView(m_impl->renderTargets[i].Get(), nullptr, rtvHandle);
        rtvHandle.ptr += m_impl->rtvDescriptorSize;
    }

    throwIfFailed(m_impl->device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                         IID_PPV_ARGS(&m_impl->commandAllocator)),
                  "CreateCommandAllocator");
    throwIfFailed(m_impl->device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                    m_impl->commandAllocator.Get(), nullptr,
                                                    IID_PPV_ARGS(&m_impl->commandList)),
                  "CreateCommandList");
    m_impl->commandList->Close();

    throwIfFailed(m_impl->device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_impl->fence)),
                  "CreateFence");
    m_impl->fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);

    core::Log::info("Direct3D 12 — dispositivo criado");
}

D3D12Device::~D3D12Device() {
    if (m_impl->fenceEvent) {
        CloseHandle(m_impl->fenceEvent);
    }
}

void D3D12Device::resize(int width, int height) {
    m_impl->swapchainWrapper.resize(width, height);
}

void D3D12Device::beginFrame() {
    m_impl->frameIndex = m_impl->swapchain->GetCurrentBackBufferIndex();
    if (m_impl->fence->GetCompletedValue() < m_impl->fenceValue) {
        m_impl->fence->SetEventOnCompletion(m_impl->fenceValue, m_impl->fenceEvent);
        WaitForSingleObject(m_impl->fenceEvent, INFINITE);
    }
    throwIfFailed(m_impl->commandAllocator->Reset(), "CommandAllocator Reset");
    throwIfFailed(m_impl->commandList->Reset(m_impl->commandAllocator.Get(), nullptr), "CommandList Reset");
}

void D3D12Device::endFrame() {}

void D3D12Device::clear(const rhi::ClearColor& color) {
    m_impl->clearColor = color;
    D3D12_RESOURCE_BARRIER barrier{
        .Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
        .Transition = {
            .pResource = m_impl->renderTargets[m_impl->frameIndex].Get(),
            .Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
            .StateBefore = D3D12_RESOURCE_STATE_PRESENT,
            .StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET,
        },
    };
    m_impl->commandList->ResourceBarrier(1, &barrier);

    D3D12_CPU_DESCRIPTOR_HANDLE rtv = m_impl->rtvHeap->GetCPUDescriptorHandleForHeapStart();
    rtv.ptr += m_impl->frameIndex * m_impl->rtvDescriptorSize;

    const float clearColor[] = {color.r, color.g, color.b, color.a};
    m_impl->commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
    m_impl->commandList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
}

void D3D12Device::present() {
    D3D12_RESOURCE_BARRIER barrier{
        .Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
        .Transition = {
            .pResource = m_impl->renderTargets[m_impl->frameIndex].Get(),
            .Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
            .StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET,
            .StateAfter = D3D12_RESOURCE_STATE_PRESENT,
        },
    };
    m_impl->commandList->ResourceBarrier(1, &barrier);
    throwIfFailed(m_impl->commandList->Close(), "CommandList Close");

    ID3D12CommandList* lists[] = {m_impl->commandList.Get()};
    m_impl->queue->ExecuteCommandLists(1, lists);
    throwIfFailed(m_impl->swapchain->Present(m_impl->vsync ? 1 : 0, 0), "Present");

    ++m_impl->fenceValue;
    throwIfFailed(m_impl->queue->Signal(m_impl->fence.Get(), m_impl->fenceValue), "Signal");
}

rhi::BufferPtr D3D12Device::createBuffer(const rhi::BufferDesc& desc) {
    D3D12_HEAP_PROPERTIES heapProps{.Type = D3D12_HEAP_TYPE_UPLOAD};
    D3D12_RESOURCE_DESC resourceDesc{
        .Dimension = D3D12_RESOURCE_DIMENSION_BUFFER,
        .Width = desc.size,
        .Height = 1,
        .DepthOrArraySize = 1,
        .MipLevels = 1,
        .SampleDesc = {1, 0},
        .Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR,
    };
    Microsoft::WRL::ComPtr<ID3D12Resource> resource;
    throwIfFailed(m_impl->device->CreateCommittedResource(
                      &heapProps, D3D12_HEAP_FLAG_NONE, &resourceDesc,
                      D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&resource)),
                  "CreateCommittedResource buffer");

    if (desc.initialData) {
        void* mapped = nullptr;
        resource->Map(0, nullptr, &mapped);
        std::memcpy(mapped, desc.initialData, desc.size);
        resource->Unmap(0, nullptr);
    }

    return std::make_unique<D3D12Buffer>(resource, desc.size);
}

rhi::TexturePtr D3D12Device::createTexture(const rhi::TextureDesc& desc) {
    D3D12_HEAP_PROPERTIES heapProps{.Type = D3D12_HEAP_TYPE_DEFAULT};
    D3D12_RESOURCE_DESC resourceDesc{
        .Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D,
        .Width = desc.width,
        .Height = desc.height,
        .DepthOrArraySize = 1,
        .MipLevels = 1,
        .Format = DXGI_FORMAT_R8G8B8A8_UNORM,
        .SampleDesc = {1, 0},
    };
    Microsoft::WRL::ComPtr<ID3D12Resource> resource;
    throwIfFailed(m_impl->device->CreateCommittedResource(
                      &heapProps, D3D12_HEAP_FLAG_NONE, &resourceDesc,
                      D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&resource)),
                  "CreateCommittedResource texture");
    return std::make_unique<D3D12Texture>(resource, desc.width, desc.height, desc.format);
}

rhi::ShaderModulePtr D3D12Device::createShaderModule(const rhi::ShaderModuleDesc& desc) {
    Microsoft::WRL::ComPtr<ID3DBlob> blob;
    throwIfFailed(D3DCreateBlob(desc.bytecode.size(), &blob), "D3DCreateBlob");
    std::memcpy(blob->GetBufferPointer(), desc.bytecode.data(), desc.bytecode.size());
    return std::make_unique<D3D12ShaderModule>(desc.stage, blob);
}

rhi::PipelinePtr D3D12Device::createGraphicsPipeline(const rhi::GraphicsPipelineDesc& desc) {
    const auto* vs = dynamic_cast<const D3D12ShaderModule*>(desc.vertexShader.get());
    const auto* fs = dynamic_cast<const D3D12ShaderModule*>(desc.fragmentShader.get());
    if (!vs || !fs) {
        throw std::runtime_error("Shaders D3D12 inválidos");
    }

    D3D12_ROOT_SIGNATURE_DESC rootDesc{.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};
    Microsoft::WRL::ComPtr<ID3DBlob> signature;
    Microsoft::WRL::ComPtr<ID3DBlob> error;
    D3D12SerializeRootSignature(&rootDesc, D3D_ROOT_SIGNATURE_VERSION_1, &signature, &error);

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSig;
    throwIfFailed(m_impl->device->CreateRootSignature(0, signature->GetBufferPointer(),
                                                      signature->GetBufferSize(),
                                                      IID_PPV_ARGS(&rootSig)),
                  "CreateRootSignature");

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{
        .pRootSignature = rootSig.Get(),
        .VS = {vs->blob()->GetBufferPointer(), vs->blob()->GetBufferSize()},
        .PS = {fs->blob()->GetBufferPointer(), fs->blob()->GetBufferSize()},
        .RasterizerState = {
            .FillMode = D3D12_FILL_MODE_SOLID,
            .CullMode = D3D12_CULL_MODE_BACK,
            .FrontCounterClockwise = FALSE,
        },
        .PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,
        .NumRenderTargets = 1,
        .RTVFormats = {DXGI_FORMAT_R8G8B8A8_UNORM},
        .SampleDesc = {1, 0},
    };

    Microsoft::WRL::ComPtr<ID3D12PipelineState> pso;
    throwIfFailed(m_impl->device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)),
                  "CreateGraphicsPipelineState");

    return std::make_unique<D3D12Pipeline>(pso, rootSig);
}

rhi::ICommandBuffer& D3D12Device::commandBuffer() {
    return m_impl->commandBufferWrapper;
}

rhi::ISwapchain& D3D12Device::swapchain() {
    return m_impl->swapchainWrapper;
}

} // namespace engine::render::backends::d3d12
