#pragma once

#include "city_map.hpp"

namespace engine::world {

/// Stub de streaming — vertical slice usa um único chunk.
class WorldStreaming {
public:
    explicit WorldStreaming(CityLayout layout) : m_layout(std::move(layout)) {}
    [[nodiscard]] const CityLayout& layout() const { return m_layout; }

private:
    CityLayout m_layout;
};

} // namespace engine::world
