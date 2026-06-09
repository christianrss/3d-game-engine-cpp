#pragma once

/// @brief Tipos compartilhados entre todos os backends gráficos.

#include <cstdint>
#include <string_view>

namespace engine::render::rhi {

enum class BackendType {
    D3D12,
    Vulkan,
    OpenGL,
};

enum class Format {
    Unknown,
    R8G8B8A8_UNORM,
    B8G8R8A8_UNORM,
    D32_SFLOAT,
    D24_UNORM_S8_UINT,
};

enum class BufferUsage : uint32_t {
    None = 0,
    Vertex = 1 << 0,
    Index = 1 << 1,
    Uniform = 1 << 2,
    Storage = 1 << 3,
};

inline BufferUsage operator|(BufferUsage a, BufferUsage b) {
    return static_cast<BufferUsage>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

enum class TextureUsage : uint32_t {
    None = 0,
    Sampled = 1 << 0,
    RenderTarget = 1 << 1,
    DepthStencil = 1 << 2,
};

inline TextureUsage operator|(TextureUsage a, TextureUsage b) {
    return static_cast<TextureUsage>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

enum class PrimitiveTopology {
    TriangleList,
    TriangleStrip,
    LineList,
};

enum class CompareOp {
    Never,
    Less,
    Equal,
    LessOrEqual,
    Greater,
    NotEqual,
    GreaterOrEqual,
    Always,
};

enum class BlendOp {
    Add,
    Subtract,
    ReverseSubtract,
    Min,
    Max,
};

struct ClearColor {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;
};

struct ClearDepth {
    float depth = 1.0f;
    uint32_t stencil = 0;
};

struct Viewport {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    float minDepth = 0.0f;
    float maxDepth = 1.0f;
};

struct DeviceDesc {
    BackendType backend = BackendType::Vulkan;
    void* window = nullptr;
    int width = 1280;
    int height = 720;
    bool vsync = true;
};

constexpr std::string_view backendTypeName(BackendType type) {
    switch (type) {
    case BackendType::D3D12: return "D3D12";
    case BackendType::Vulkan: return "Vulkan";
    case BackendType::OpenGL: return "OpenGL";
    }
    return "Unknown";
}

/// Cor de identidade por backend (milestone Fase 0).
constexpr ClearColor backendIdentityColor(BackendType type) {
    switch (type) {
    case BackendType::D3D12: return {0.08f, 0.10f, 0.28f, 1.0f};   // azul escuro
    case BackendType::Vulkan: return {0.28f, 0.08f, 0.10f, 1.0f};  // vermelho escuro
    case BackendType::OpenGL: return {0.08f, 0.24f, 0.12f, 1.0f};  // verde escuro
    }
    return {0.05f, 0.05f, 0.05f, 1.0f};
}

} // namespace engine::render::rhi
