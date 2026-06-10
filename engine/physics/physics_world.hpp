#pragma once

/// @brief Wrapper didático sobre Jolt Physics.
/// Ver docs/pt-BR/04-fisica-orbital.md

#include "engine/math/types.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <vector>

namespace engine::physics {

enum class CollisionLayer : uint8_t {
    Ground = 0,
    Player = 1,
    Stone = 2,
    Structure = 3,
    Target = 4,
};

struct PhysicsBodyDesc {
    math::Vec3 position{0.0f};
    math::Vec3 halfExtents{0.5f, 0.9f, 0.5f};
    float mass = 80.0f;
    bool dynamic = true;
    CollisionLayer layer = CollisionLayer::Ground;
    float friction = 0.85f;
    float restitution = 0.05f;
};

using BodyId = uint32_t;
using ConstraintId = uint32_t;
constexpr BodyId kInvalidBody = 0;
constexpr ConstraintId kInvalidConstraint = 0;

struct ContactEvent {
    BodyId bodyA = kInvalidBody;
    BodyId bodyB = kInvalidBody;
    math::Vec3 point{};
    math::Vec3 normal{0.0f, 1.0f, 0.0f};
    float impulse = 0.0f;
};

class PhysicsWorld {
public:
    PhysicsWorld();
    ~PhysicsWorld();

    void setGravity(const math::Vec3& gravity);
    void step(float dt);

    BodyId createCapsuleBody(const PhysicsBodyDesc& desc);
    BodyId createBoxBody(const PhysicsBodyDesc& desc);
    BodyId createDynamicBoxBody(const PhysicsBodyDesc& desc);
    BodyId createSphereBody(const PhysicsBodyDesc& desc, float radius);
    BodyId createConvexHullBody(const PhysicsBodyDesc& desc, std::span<const math::Vec3> vertices);

    void removeBody(BodyId id);
    void setBodyMotionDynamic(BodyId id);

    void setBodyPosition(BodyId id, const math::Vec3& position);
    void setBodyRotationYaw(BodyId id, float yawRadians);
    void setBodyRotation(BodyId id, const math::Quat& rotation);
    [[nodiscard]] float getBodyRotationYaw(BodyId id) const;
    [[nodiscard]] math::Quat getBodyRotation(BodyId id) const;
    [[nodiscard]] math::Vec3 getBodyPosition(BodyId id) const;
    [[nodiscard]] math::Vec3 getBodyVelocity(BodyId id) const;
    [[nodiscard]] math::Vec3 getBodyAngularVelocity(BodyId id) const;

    void applyImpulse(BodyId id, const math::Vec3& impulse);
    void applyAngularImpulse(BodyId id, const math::Vec3& impulse);
    void setBodyLinearVelocity(BodyId id, const math::Vec3& velocity);
    void setBodyFriction(BodyId id, float friction);
    void setBodyRestitution(BodyId id, float restitution);

    ConstraintId createFixedConstraint(BodyId bodyA, BodyId bodyB);
    void removeConstraint(ConstraintId id);
    void clear();

    void drainContactEvents(std::vector<ContactEvent>& out);

    struct RaycastHit {
        bool hit = false;
        math::Vec3 point{};
        math::Vec3 normal{0.0f, 1.0f, 0.0f};
        float distance = 0.0f;
        BodyId bodyId = kInvalidBody;
    };
    [[nodiscard]] RaycastHit castRay(const math::Vec3& origin, const math::Vec3& direction, float maxDistance) const;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace engine::physics
