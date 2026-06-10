#include "physics_world.hpp"

#include "engine/core/log.hpp"
#include "engine/math/orbital.hpp"

#include <Jolt/Jolt.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>

#include <cmath>
#include <glm/glm.hpp>
#include <thread>
#include <unordered_map>

JPH_SUPPRESS_WARNINGS

namespace engine::physics {

namespace {
class BroadPhaseLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface {
public:
    BroadPhaseLayerInterfaceImpl() { mObjectToBroadPhase[0] = JPH::BroadPhaseLayer(0); }
    uint32_t GetNumBroadPhaseLayers() const override { return 1; }
    JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer) const override { return JPH::BroadPhaseLayer(0); }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer) const override { return "Default"; }
#endif
private:
    JPH::BroadPhaseLayer mObjectToBroadPhase[1];
};

class ObjectVsBroadPhaseLayerFilterImpl final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer, JPH::BroadPhaseLayer) const override { return true; }
};

class ObjectLayerPairFilterImpl final : public JPH::ObjectLayerPairFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer, JPH::ObjectLayer) const override { return true; }
};
} // namespace

struct PhysicsWorld::Impl {
    std::unique_ptr<JPH::TempAllocatorImpl> tempAllocator;
    std::unique_ptr<JPH::JobSystemThreadPool> jobSystem;
    BroadPhaseLayerInterfaceImpl broadPhase;
    ObjectVsBroadPhaseLayerFilterImpl objectVsBroadPhase;
    ObjectLayerPairFilterImpl objectLayerPair;
    std::unique_ptr<JPH::PhysicsSystem> system;
    std::unordered_map<BodyId, JPH::BodyID> bodies;
    BodyId nextId = 1;
    math::Vec3 gravity{0.0f, -math::kLunarGravity, 0.0f};
};

PhysicsWorld::PhysicsWorld() : m_impl(std::make_unique<Impl>()) {
    JPH::RegisterDefaultAllocator();
    JPH::Factory::sInstance = new JPH::Factory();
    JPH::RegisterTypes();

    m_impl->tempAllocator = std::make_unique<JPH::TempAllocatorImpl>(10 * 1024 * 1024);
    m_impl->jobSystem = std::make_unique<JPH::JobSystemThreadPool>();
    m_impl->jobSystem->Init(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers,
                            static_cast<int>(std::thread::hardware_concurrency()));

    m_impl->system = std::make_unique<JPH::PhysicsSystem>();
    m_impl->system->Init(2048, 0, 1024, 1024,
                         m_impl->broadPhase, m_impl->objectVsBroadPhase, m_impl->objectLayerPair);
    m_impl->system->SetGravity(JPH::Vec3(m_impl->gravity.x, m_impl->gravity.y, m_impl->gravity.z));
    core::Log::info("Jolt Physics inicializado — gravidade ({}, {}, {})",
                    m_impl->gravity.x, m_impl->gravity.y, m_impl->gravity.z);
}

PhysicsWorld::~PhysicsWorld() {
    delete JPH::Factory::sInstance;
    JPH::Factory::sInstance = nullptr;
}

void PhysicsWorld::setGravity(const math::Vec3& gravity) {
    m_impl->gravity = gravity;
    m_impl->system->SetGravity(JPH::Vec3(gravity.x, gravity.y, gravity.z));
}

void PhysicsWorld::step(float dt) {
    m_impl->system->Update(dt, 1, m_impl->tempAllocator.get(), m_impl->jobSystem.get());
}

BodyId PhysicsWorld::createCapsuleBody(const PhysicsBodyDesc& desc) {
    JPH::CapsuleShapeSettings shapeSettings(desc.halfExtents.y, desc.halfExtents.x);
    JPH::ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();
    JPH::BodyCreationSettings settings(shapeResult.Get(), JPH::RVec3(desc.position.x, desc.position.y, desc.position.z),
                                       JPH::Quat::sIdentity(),
                                       desc.dynamic ? JPH::EMotionType::Dynamic : JPH::EMotionType::Static,
                                       JPH::ObjectLayer{0});
    settings.mMassPropertiesOverride.mMass = desc.mass;
    const JPH::BodyID bodyId = m_impl->system->GetBodyInterface().CreateAndAddBody(
        settings, desc.dynamic ? JPH::EActivation::Activate : JPH::EActivation::DontActivate);
    const BodyId id = m_impl->nextId++;
    m_impl->bodies[id] = bodyId;
    return id;
}

BodyId PhysicsWorld::createBoxBody(const PhysicsBodyDesc& desc) {
    JPH::BoxShapeSettings shapeSettings(JPH::Vec3(desc.halfExtents.x, desc.halfExtents.y, desc.halfExtents.z));
    JPH::ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();
    JPH::BodyCreationSettings settings(shapeResult.Get(), JPH::RVec3(desc.position.x, desc.position.y, desc.position.z),
                                       JPH::Quat::sIdentity(), JPH::EMotionType::Static, JPH::ObjectLayer{0});
    const JPH::BodyID bodyId = m_impl->system->GetBodyInterface().CreateAndAddBody(settings, JPH::EActivation::DontActivate);
    const BodyId id = m_impl->nextId++;
    m_impl->bodies[id] = bodyId;
    return id;
}

BodyId PhysicsWorld::createDynamicBoxBody(const PhysicsBodyDesc& desc) {
    JPH::BoxShapeSettings shapeSettings(JPH::Vec3(desc.halfExtents.x, desc.halfExtents.y, desc.halfExtents.z));
    JPH::ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();
    JPH::BodyCreationSettings settings(shapeResult.Get(), JPH::RVec3(desc.position.x, desc.position.y, desc.position.z),
                                       JPH::Quat::sIdentity(), JPH::EMotionType::Dynamic, JPH::ObjectLayer{0});
    settings.mMassPropertiesOverride.mMass = desc.mass;
    settings.mFriction = 0.85f;
    settings.mRestitution = 0.05f;
    const JPH::BodyID bodyId = m_impl->system->GetBodyInterface().CreateAndAddBody(settings, JPH::EActivation::Activate);
    const BodyId id = m_impl->nextId++;
    m_impl->bodies[id] = bodyId;
    return id;
}

void PhysicsWorld::setBodyRotationYaw(BodyId id, float yawRadians) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    const JPH::Quat rot = JPH::Quat::sRotation(JPH::Vec3::sAxisY(), yawRadians);
    m_impl->system->GetBodyInterface().SetRotation(it->second, rot, JPH::EActivation::Activate);
}

float PhysicsWorld::getBodyRotationYaw(BodyId id) const {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return 0.0f;
    const JPH::Quat rot = m_impl->system->GetBodyInterface().GetRotation(it->second);
    return std::atan2(2.0f * (rot.GetW() * rot.GetY() + rot.GetX() * rot.GetZ()),
                      1.0f - 2.0f * (rot.GetY() * rot.GetY() + rot.GetZ() * rot.GetZ()));
}

void PhysicsWorld::setBodyPosition(BodyId id, const math::Vec3& position) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->system->GetBodyInterface().SetPosition(it->second, JPH::RVec3(position.x, position.y, position.z),
                                                 JPH::EActivation::Activate);
}

math::Vec3 PhysicsWorld::getBodyPosition(BodyId id) const {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return {};
    JPH::RVec3 pos = m_impl->system->GetBodyInterface().GetCenterOfMassPosition(it->second);
    return {static_cast<float>(pos.GetX()), static_cast<float>(pos.GetY()), static_cast<float>(pos.GetZ())};
}

math::Vec3 PhysicsWorld::getBodyVelocity(BodyId id) const {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return {};
    JPH::Vec3 vel = m_impl->system->GetBodyInterface().GetLinearVelocity(it->second);
    return {vel.GetX(), vel.GetY(), vel.GetZ()};
}

void PhysicsWorld::applyImpulse(BodyId id, const math::Vec3& impulse) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->system->GetBodyInterface().AddImpulse(it->second, JPH::Vec3(impulse.x, impulse.y, impulse.z));
}

void PhysicsWorld::setBodyLinearVelocity(BodyId id, const math::Vec3& velocity) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->system->GetBodyInterface().SetLinearVelocity(it->second, JPH::Vec3(velocity.x, velocity.y, velocity.z));
}

PhysicsWorld::RaycastHit PhysicsWorld::castRay(const math::Vec3& origin, const math::Vec3& direction,
                                               float maxDistance) const {
    RaycastHit result;
    if (maxDistance <= 0.0f) return result;

    const math::Vec3 dir = glm::length(direction) > 0.0f ? glm::normalize(direction) : math::Vec3(0.0f, 0.0f, 1.0f);
    JPH::RRayCast ray(JPH::RVec3(origin.x, origin.y, origin.z),
                      JPH::Vec3(dir.x * maxDistance, dir.y * maxDistance, dir.z * maxDistance));
    JPH::RayCastResult hit;
    if (!m_impl->system->GetNarrowPhaseQuery().CastRay(ray, hit)) {
        return result;
    }

    result.hit = true;
    result.distance = hit.mFraction * maxDistance;
    result.point = origin + dir * result.distance;
    return result;
}

} // namespace engine::physics
