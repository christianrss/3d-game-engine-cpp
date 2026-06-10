#pragma once

/// @brief Wrapper didático sobre Jolt Physics.
/// Ver docs/pt-BR/04-fisica-orbital.md

#include "engine/math/types.hpp"

#include <cstdint>
#include <memory>

namespace engine::physics {

struct PhysicsBodyDesc {
    math::Vec3 position{0.0f};
    math::Vec3 halfExtents{0.5f, 0.9f, 0.5f};
    float mass = 80.0f;
    bool dynamic = true;
};

using BodyId = uint32_t;
constexpr BodyId kInvalidBody = 0;

class PhysicsWorld {
public:
    PhysicsWorld();
    ~PhysicsWorld();

    void setGravity(const math::Vec3& gravity);
    void step(float dt);

    BodyId createCapsuleBody(const PhysicsBodyDesc& desc);
    BodyId createBoxBody(const PhysicsBodyDesc& desc);
    BodyId createDynamicBoxBody(const PhysicsBodyDesc& desc);
    void setBodyPosition(BodyId id, const math::Vec3& position);
    void setBodyRotationYaw(BodyId id, float yawRadians);
    [[nodiscard]] float getBodyRotationYaw(BodyId id) const;
    [[nodiscard]] math::Vec3 getBodyPosition(BodyId id) const;
    [[nodiscard]] math::Vec3 getBodyVelocity(BodyId id) const;
    void applyImpulse(BodyId id, const math::Vec3& impulse);
    void setBodyLinearVelocity(BodyId id, const math::Vec3& velocity);

    struct RaycastHit {
        bool hit = false;
        math::Vec3 point{};
        math::Vec3 normal{0.0f, 1.0f, 0.0f};
        float distance = 0.0f;
    };
    [[nodiscard]] RaycastHit castRay(const math::Vec3& origin, const math::Vec3& direction, float maxDistance) const;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace engine::physics
