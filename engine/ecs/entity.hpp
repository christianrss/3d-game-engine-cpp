#pragma once

#include <cstdint>

namespace engine::ecs {

using EntityId = uint32_t;
constexpr EntityId kInvalidEntity = 0;

struct Entity {
    EntityId id = kInvalidEntity;
    uint32_t generation = 0;

    [[nodiscard]] bool valid() const { return id != kInvalidEntity; }
    [[nodiscard]] bool operator==(const Entity& other) const {
        return id == other.id && generation == other.generation;
    }
};

} // namespace engine::ecs
