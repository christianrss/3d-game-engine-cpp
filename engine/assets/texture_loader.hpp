#pragma once

#include "engine/math/types.hpp"
#include "engine/render/rhi/device.hpp"
#include "engine/render/rhi/texture.hpp"

#include <string>

namespace engine::assets {

/// Carrega textura 2D do disco (PNG/JPG/HDR via stb) para GPU.
[[nodiscard]] render::rhi::TexturePtr loadTexture2D(render::rhi::IDevice& device, const std::string& path);

/// Sobe pixels RGBA8 já decodificados (ex.: imagens embutidas em glTF).
[[nodiscard]] render::rhi::TexturePtr uploadTextureRgba(render::rhi::IDevice& device, int width, int height,
                                                          const uint8_t* pixels);

/// Cor ambiente média extraída de HDR (fallback se arquivo ausente).
[[nodiscard]] math::Vec3 loadHdrAmbientColor(const std::string& path);

/// HDR equirectangular tonemapped para skybox (RGBA8).
[[nodiscard]] render::rhi::TexturePtr loadHdrEquirect(render::rhi::IDevice& device, const std::string& path);

} // namespace engine::assets
