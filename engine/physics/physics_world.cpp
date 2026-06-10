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
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Constraints/FixedConstraint.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>

#include <cmath>
#include <glm/glm.hpp>
#include <mutex>
#include <thread>
#include <unordered_map>

JPH_SUPPRESS_WARNINGS

namespace engine::physics {

namespace {

constexpr uint32_t kNumLayers = 5;

JPH::ObjectLayer toObjectLayer(CollisionLayer layer) {
    return JPH::ObjectLayer(static_cast<uint8_t>(layer));
}

math::Quat fromJoltQuat(const JPH::Quat& q) {
    return {q.GetX(), q.GetY(), q.GetZ(), q.GetW()};
}

JPH::Quat toJoltQuat(const math::Quat& q) {
    return JPH::Quat(q.x, q.y, q.z, q.w);
}

class BroadPhaseLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface {
public:
    BroadPhaseLayerInterfaceImpl() {
        for (uint32_t i = 0; i < kNumLayers; ++i) {
            mObjectToBroadPhase[i] = JPH::BroadPhaseLayer(i);
        }
    }
    uint32_t GetNumBroadPhaseLayers() const override { return kNumLayers; }
    JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer layer) const override {
        return mObjectToBroadPhase[layer < kNumLayers ? layer : 0];
    }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer layer) const override {
        switch (static_cast<uint8_t>(layer)) {
        case 0: return "Ground";
        case 1: return "Player";
        case 2: return "Stone";
        case 3: return "Structure";
        case 4: return "Target";
        default: return "Unknown";
        }
    }
#endif
private:
    JPH::BroadPhaseLayer mObjectToBroadPhase[kNumLayers];
};

class ObjectVsBroadPhaseLayerFilterImpl final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer, JPH::BroadPhaseLayer) const override { return true; }
};

class ObjectLayerPairFilterImpl final : public JPH::ObjectLayerPairFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer a, JPH::ObjectLayer b) const override {
        if (a >= kNumLayers || b >= kNumLayers) return true;
        if (a == static_cast<JPH::ObjectLayer>(CollisionLayer::Player) &&
            b == static_cast<JPH::ObjectLayer>(CollisionLayer::Player)) {
            return false;
        }
        return true;
    }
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
    std::unordered_map<JPH::BodyID, BodyId> reverseBodies;
    std::unordered_map<ConstraintId, JPH::Constraint*> constraints;
    BodyId nextId = 1;
    ConstraintId nextConstraintId = 1;
    math::Vec3 gravity{0.0f, -math::kLunarGravity, 0.0f};
    std::vector<ContactEvent> pendingContacts;
    std::mutex contactMutex;

    BodyId bodyIdFromJolt(JPH::BodyID joltId) const {
        const auto it = reverseBodies.find(joltId);
        return it != reverseBodies.end() ? it->second : kInvalidBody;
    }

    class ContactListenerImpl final : public JPH::ContactListener {
    public:
        explicit ContactListenerImpl(Impl* owner) : m_owner(owner) {}

        void OnContactAdded(const JPH::Body& body1, const JPH::Body& body2,
                            const JPH::ContactManifold& manifold, JPH::ContactSettings&) override {
            const JPH::Vec3 v1 = body1.GetLinearVelocity();
            const JPH::Vec3 v2 = body2.GetLinearVelocity();
            const JPH::Vec3 relVel = v1 - v2;
            const float approachSpeed = std::abs(relVel.Dot(manifold.mWorldSpaceNormal));
            if (approachSpeed < 0.5f) return;

            ContactEvent evt;
            evt.bodyA = m_owner->bodyIdFromJolt(body1.GetID());
            evt.bodyB = m_owner->bodyIdFromJolt(body2.GetID());
            if (evt.bodyA == kInvalidBody || evt.bodyB == kInvalidBody) return;

            evt.point = {static_cast<float>(manifold.mBaseOffset.GetX()),
                         static_cast<float>(manifold.mBaseOffset.GetY()),
                         static_cast<float>(manifold.mBaseOffset.GetZ())};
            evt.normal = {manifold.mWorldSpaceNormal.GetX(), manifold.mWorldSpaceNormal.GetY(),
                          manifold.mWorldSpaceNormal.GetZ()};

            float invMassSum = 0.0f;
            if (body1.IsDynamic()) {
                invMassSum += body1.GetMotionProperties()->GetInverseMass();
            }
            if (body2.IsDynamic()) {
                invMassSum += body2.GetMotionProperties()->GetInverseMass();
            }
            const float effectiveMass = invMassSum > 0.0f ? 1.0f / invMassSum : 1.0f;
            evt.impulse = approachSpeed * effectiveMass;

            std::lock_guard lock(m_owner->contactMutex);
            m_owner->pendingContacts.push_back(evt);
        }

    private:
        Impl* m_owner;
    };

    std::unique_ptr<ContactListenerImpl> contactListener;

    JPH::BodyInterface& bodyIface() { return system->GetBodyInterface(); }

    BodyId registerBody(JPH::BodyID joltId) {
        const BodyId id = nextId++;
        bodies[id] = joltId;
        reverseBodies[joltId] = id;
        return id;
    }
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
    m_impl->system->Init(4096, 0, 2048, 2048,
                         m_impl->broadPhase, m_impl->objectVsBroadPhase, m_impl->objectLayerPair);
    m_impl->system->SetGravity(JPH::Vec3(m_impl->gravity.x, m_impl->gravity.y, m_impl->gravity.z));

    m_impl->contactListener = std::make_unique<Impl::ContactListenerImpl>(m_impl.get());
    m_impl->system->SetContactListener(m_impl->contactListener.get());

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
                                       toObjectLayer(desc.layer));
    settings.mMassPropertiesOverride.mMass = desc.mass;
    settings.mFriction = desc.friction;
    settings.mRestitution = desc.restitution;
    const JPH::BodyID bodyId = m_impl->bodyIface().CreateAndAddBody(
        settings, desc.dynamic ? JPH::EActivation::Activate : JPH::EActivation::DontActivate);
    return m_impl->registerBody(bodyId);
}

BodyId PhysicsWorld::createBoxBody(const PhysicsBodyDesc& desc) {
    JPH::BoxShapeSettings shapeSettings(JPH::Vec3(desc.halfExtents.x, desc.halfExtents.y, desc.halfExtents.z));
    JPH::ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();
    JPH::BodyCreationSettings settings(shapeResult.Get(), JPH::RVec3(desc.position.x, desc.position.y, desc.position.z),
                                       JPH::Quat::sIdentity(), JPH::EMotionType::Static, toObjectLayer(desc.layer));
    settings.mFriction = desc.friction;
    settings.mRestitution = desc.restitution;
    const JPH::BodyID bodyId = m_impl->bodyIface().CreateAndAddBody(settings, JPH::EActivation::DontActivate);
    return m_impl->registerBody(bodyId);
}

BodyId PhysicsWorld::createDynamicBoxBody(const PhysicsBodyDesc& desc) {
    JPH::BoxShapeSettings shapeSettings(JPH::Vec3(desc.halfExtents.x, desc.halfExtents.y, desc.halfExtents.z));
    JPH::ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();
    JPH::BodyCreationSettings settings(shapeResult.Get(), JPH::RVec3(desc.position.x, desc.position.y, desc.position.z),
                                       JPH::Quat::sIdentity(), JPH::EMotionType::Dynamic, toObjectLayer(desc.layer));
    settings.mMassPropertiesOverride.mMass = desc.mass;
    settings.mFriction = desc.friction;
    settings.mRestitution = desc.restitution;
    const JPH::BodyID bodyId = m_impl->bodyIface().CreateAndAddBody(settings, JPH::EActivation::Activate);
    return m_impl->registerBody(bodyId);
}

BodyId PhysicsWorld::createSphereBody(const PhysicsBodyDesc& desc, float radius) {
    JPH::SphereShapeSettings shapeSettings(radius);
    JPH::ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();
    JPH::BodyCreationSettings settings(shapeResult.Get(), JPH::RVec3(desc.position.x, desc.position.y, desc.position.z),
                                       JPH::Quat::sIdentity(),
                                       desc.dynamic ? JPH::EMotionType::Dynamic : JPH::EMotionType::Static,
                                       toObjectLayer(desc.layer));
    settings.mMassPropertiesOverride.mMass = desc.mass;
    settings.mFriction = desc.friction;
    settings.mRestitution = desc.restitution;
    const JPH::BodyID bodyId = m_impl->bodyIface().CreateAndAddBody(
        settings, desc.dynamic ? JPH::EActivation::Activate : JPH::EActivation::DontActivate);
    return m_impl->registerBody(bodyId);
}

BodyId PhysicsWorld::createConvexHullBody(const PhysicsBodyDesc& desc, std::span<const math::Vec3> vertices) {
    JPH::Array<JPH::Vec3> points;
    points.reserve(static_cast<int>(vertices.size()));
    for (const math::Vec3& v : vertices) {
        points.push_back(JPH::Vec3(v.x, v.y, v.z));
    }
    JPH::ConvexHullShapeSettings shapeSettings(points);
    JPH::ShapeSettings::ShapeResult shapeResult = shapeSettings.Create();
    if (shapeResult.HasError()) {
        core::Log::error("ConvexHull shape error: {}", shapeResult.GetError().c_str());
        return kInvalidBody;
    }
    JPH::BodyCreationSettings settings(shapeResult.Get(), JPH::RVec3(desc.position.x, desc.position.y, desc.position.z),
                                       JPH::Quat::sIdentity(),
                                       desc.dynamic ? JPH::EMotionType::Dynamic : JPH::EMotionType::Static,
                                       toObjectLayer(desc.layer));
    settings.mMassPropertiesOverride.mMass = desc.mass;
    settings.mFriction = desc.friction;
    settings.mRestitution = desc.restitution;
    const JPH::BodyID bodyId = m_impl->bodyIface().CreateAndAddBody(
        settings, desc.dynamic ? JPH::EActivation::Activate : JPH::EActivation::DontActivate);
    return m_impl->registerBody(bodyId);
}

void PhysicsWorld::removeBody(BodyId id) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->reverseBodies.erase(it->second);
    m_impl->bodyIface().RemoveBody(it->second);
    m_impl->bodyIface().DestroyBody(it->second);
    m_impl->bodies.erase(it);
}

void PhysicsWorld::setBodyMotionDynamic(BodyId id) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->bodyIface().SetMotionType(it->second, JPH::EMotionType::Dynamic, JPH::EActivation::Activate);
}

void PhysicsWorld::setBodyRotationYaw(BodyId id, float yawRadians) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    const JPH::Quat rot = JPH::Quat::sRotation(JPH::Vec3::sAxisY(), yawRadians);
    m_impl->bodyIface().SetRotation(it->second, rot, JPH::EActivation::Activate);
}

void PhysicsWorld::setBodyRotation(BodyId id, const math::Quat& rotation) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->bodyIface().SetRotation(it->second, toJoltQuat(rotation), JPH::EActivation::Activate);
}

float PhysicsWorld::getBodyRotationYaw(BodyId id) const {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return 0.0f;
    const JPH::Quat rot = const_cast<PhysicsWorld*>(this)->m_impl->bodyIface().GetRotation(it->second);
    return std::atan2(2.0f * (rot.GetW() * rot.GetY() + rot.GetX() * rot.GetZ()),
                      1.0f - 2.0f * (rot.GetY() * rot.GetY() + rot.GetZ() * rot.GetZ()));
}

math::Quat PhysicsWorld::getBodyRotation(BodyId id) const {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return math::Quat(1.0f, 0.0f, 0.0f, 0.0f);
    const JPH::Quat rot = const_cast<PhysicsWorld*>(this)->m_impl->bodyIface().GetRotation(it->second);
    return fromJoltQuat(rot);
}

void PhysicsWorld::setBodyPosition(BodyId id, const math::Vec3& position) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->bodyIface().SetPosition(it->second, JPH::RVec3(position.x, position.y, position.z),
                                       JPH::EActivation::Activate);
}

math::Vec3 PhysicsWorld::getBodyPosition(BodyId id) const {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return {};
    JPH::RVec3 pos = const_cast<PhysicsWorld*>(this)->m_impl->bodyIface().GetCenterOfMassPosition(it->second);
    return {static_cast<float>(pos.GetX()), static_cast<float>(pos.GetY()), static_cast<float>(pos.GetZ())};
}

math::Vec3 PhysicsWorld::getBodyVelocity(BodyId id) const {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return {};
    JPH::Vec3 vel = const_cast<PhysicsWorld*>(this)->m_impl->bodyIface().GetLinearVelocity(it->second);
    return {vel.GetX(), vel.GetY(), vel.GetZ()};
}

math::Vec3 PhysicsWorld::getBodyAngularVelocity(BodyId id) const {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return {};
    JPH::Vec3 vel = const_cast<PhysicsWorld*>(this)->m_impl->bodyIface().GetAngularVelocity(it->second);
    return {vel.GetX(), vel.GetY(), vel.GetZ()};
}

void PhysicsWorld::applyImpulse(BodyId id, const math::Vec3& impulse) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->bodyIface().AddImpulse(it->second, JPH::Vec3(impulse.x, impulse.y, impulse.z));
}

void PhysicsWorld::applyAngularImpulse(BodyId id, const math::Vec3& impulse) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->bodyIface().AddAngularImpulse(it->second, JPH::Vec3(impulse.x, impulse.y, impulse.z));
}

void PhysicsWorld::setBodyLinearVelocity(BodyId id, const math::Vec3& velocity) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->bodyIface().SetLinearVelocity(it->second, JPH::Vec3(velocity.x, velocity.y, velocity.z));
}

void PhysicsWorld::setBodyFriction(BodyId id, float friction) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->bodyIface().SetFriction(it->second, friction);
}

void PhysicsWorld::setBodyRestitution(BodyId id, float restitution) {
    const auto it = m_impl->bodies.find(id);
    if (it == m_impl->bodies.end()) return;
    m_impl->bodyIface().SetRestitution(it->second, restitution);
}

ConstraintId PhysicsWorld::createFixedConstraint(BodyId bodyA, BodyId bodyB) {
    const auto itA = m_impl->bodies.find(bodyA);
    const auto itB = m_impl->bodies.find(bodyB);
    if (itA == m_impl->bodies.end() || itB == m_impl->bodies.end()) return kInvalidConstraint;

    JPH::BodyID joltA = itA->second;
    JPH::BodyID joltB = itB->second;
    if (joltA > joltB) std::swap(joltA, joltB);

    JPH::BodyLockWrite lockA(m_impl->system->GetBodyLockInterface(), joltA);
    JPH::BodyLockWrite lockB(m_impl->system->GetBodyLockInterface(), joltB);
    if (!lockA.Succeeded() || !lockB.Succeeded()) return kInvalidConstraint;

    JPH::FixedConstraintSettings settings;
    settings.mAutoDetectPoint = true;
    JPH::TwoBodyConstraint* constraint = settings.Create(lockA.GetBody(), lockB.GetBody());
    if (!constraint) return kInvalidConstraint;

    m_impl->system->AddConstraint(constraint);
    const ConstraintId id = m_impl->nextConstraintId++;
    m_impl->constraints[id] = constraint;
    return id;
}

void PhysicsWorld::removeConstraint(ConstraintId id) {
    const auto it = m_impl->constraints.find(id);
    if (it == m_impl->constraints.end()) return;
    m_impl->system->RemoveConstraint(it->second);
    m_impl->constraints.erase(it);
}

void PhysicsWorld::clear() {
    auto& iface = m_impl->bodyIface();
    for (const auto& [_, joltId] : m_impl->bodies) {
        iface.RemoveBody(joltId);
        iface.DestroyBody(joltId);
    }
    for (const auto& [_, constraint] : m_impl->constraints) {
        m_impl->system->RemoveConstraint(constraint);
    }
    m_impl->bodies.clear();
    m_impl->reverseBodies.clear();
    m_impl->constraints.clear();
    m_impl->nextId = 1;
    m_impl->nextConstraintId = 1;
    {
        std::lock_guard lock(m_impl->contactMutex);
        m_impl->pendingContacts.clear();
    }
}

void PhysicsWorld::drainContactEvents(std::vector<ContactEvent>& out) {
    std::lock_guard lock(m_impl->contactMutex);
    out.insert(out.end(), m_impl->pendingContacts.begin(), m_impl->pendingContacts.end());
    m_impl->pendingContacts.clear();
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
    result.bodyId = m_impl->bodyIdFromJolt(hit.mBodyID);
    return result;
}

} // namespace engine::physics
