#pragma once

#include "device.hpp"

namespace engine::render::rhi {

/// Cria o dispositivo gráfico para o backend solicitado.
DevicePtr createDevice(const DeviceDesc& desc);

} // namespace engine::render::rhi
