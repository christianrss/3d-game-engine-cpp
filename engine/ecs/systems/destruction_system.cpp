#include "destruction_system.hpp"

#include "engine/audio/audio_system.hpp"
#include "engine/ecs/components.hpp"
#include "engine/ecs/systems/stone_throw_system.hpp"
#include "engine/render/vfx/particle_system.hpp"

#include <cmath>
#include <glm/glm.hpp>
#include <random>

namespace engine::ecs::systems {

namespace {

constexpr int kMaxDynamicBodies = 200;

StoneScoreComponent* findScore(World& world) {
    for (const EntityId id : world.components<StoneScoreComponent>().entities()) {
        if (auto* s = world.components<StoneScoreComponent>().get(id)) return s;
    }
    return nullptr;
}

std::mt19937& rng() {
    static std::mt19937 gen{54321};
    return gen;
}

} // namespace

float materialBreakThreshold(BlockMaterial material) {
    switch (material) {
    case BlockMaterial::Glass: return 8.0f;
    case BlockMaterial::Wood: return 12.0f;
    case BlockMaterial::Stone: return 22.0f;
    case BlockMaterial::Concrete: return 35.0f;
    default: return 20.0f;
    }
}

int materialScoreValue(BlockMaterial material) {
    switch (material) {
    case BlockMaterial::Glass: return 150;
    case BlockMaterial::Wood: return 100;
    case BlockMaterial::Stone: return 200;
    case BlockMaterial::Concrete: return 250;
    default: return 100;
    }
}

DestructionSystem::DestructionSystem(physics::PhysicsWorld& physics, math::CinematicCamera& cinematic,
                                     audio::AudioSystem& audio, render::vfx::ParticleSystem& particles,
                                     StoneThrowSystem& throwSystem)
    : m_physics(physics)
    , m_cinematic(cinematic)
    , m_audio(audio)
    , m_particles(particles)
    , m_throwSystem(throwSystem) {}

EntityId DestructionSystem::findEntityByBody(World& world, physics::BodyId bodyId) const {
    if (bodyId == physics::kInvalidBody) return 0;

    for (const EntityId id : world.components<RigidBodyComponent>().entities()) {
        if (const auto* rb = world.components<RigidBodyComponent>().get(id)) {
            if (rb->bodyId == bodyId) return id;
        }
    }
    for (const EntityId id : world.components<DestructibleBlockComponent>().entities()) {
        if (const auto* b = world.components<DestructibleBlockComponent>().get(id)) {
            if (b->bodyId == bodyId) return id;
        }
    }
    for (const EntityId id : world.components<StoneTargetComponent>().entities()) {
        if (const auto* t = world.components<StoneTargetComponent>().get(id)) {
            if (t->bodyId == bodyId) return id;
        }
    }
    return 0;
}

void DestructionSystem::spawnFragments(World& world, const math::Vec3& center, const math::Vec3& halfExtents,
                                       BlockMaterial material, float impulse) {
    if (m_dynamicBodyCount >= kMaxDynamicBodies) return;

    std::uniform_real_distribution<float> offset(-0.3f, 0.3f);
    std::uniform_real_distribution<float> sizeScale(0.2f, 0.45f);
    const int count = 4 + static_cast<int>(impulse / 10.0f) % 4;

    for (int i = 0; i < count && m_dynamicBodyCount < kMaxDynamicBodies; ++i) {
        const float s = sizeScale(rng());
        const math::Vec3 fragHalf = halfExtents * s;
        const math::Vec3 pos = center + math::Vec3(offset(rng()), offset(rng()) + 0.2f, offset(rng()));

        const Entity frag = world.create();
        world.addComponent<TransformComponent>(frag);
        if (auto* t = world.getComponent<TransformComponent>(frag)) {
            t->world.position = pos;
            t->world.scale = fragHalf * 2.0f;
        }

        const char* mesh = "assets/stone_siege/meshes/props/block_stone.gltf";
        if (material == BlockMaterial::Wood) mesh = "assets/stone_siege/meshes/props/block_wood.gltf";
        if (material == BlockMaterial::Glass) mesh = "assets/stone_siege/meshes/props/block_glass.gltf";
        world.addComponent<MeshComponent>(frag, MeshComponent{.meshPath = mesh});

        const physics::BodyId bodyId = m_physics.createDynamicBoxBody({
            .position = pos,
            .halfExtents = fragHalf,
            .mass = 2.0f * s,
            .dynamic = true,
            .layer = physics::CollisionLayer::Structure,
            .friction = 0.6f,
            .restitution = 0.1f,
        });
        world.addComponent<RigidBodyComponent>(frag, RigidBodyComponent{.bodyId = bodyId, .mass = 2.0f});

        const math::Vec3 radial = math::normalize(pos - center + math::Vec3(0.0f, 0.5f, 0.0f));
        m_physics.applyImpulse(bodyId, radial * impulse * 0.15f);
        ++m_dynamicBodyCount;
    }
}

void DestructionSystem::breakBlock(World& world, EntityId blockId, const math::Vec3& impactPoint, float impulse) {
    auto* block = world.getComponent<DestructibleBlockComponent>(Entity{blockId});
    if (!block || block->broken) return;

    block->broken = true;
    block->health = 0.0f;

    if (block->constraintId != physics::kInvalidConstraint) {
        m_physics.removeConstraint(block->constraintId);
        block->constraintId = physics::kInvalidConstraint;
    }

    math::Vec3 halfExtents{0.5f};
    math::Vec3 center = impactPoint;
    if (auto* t = world.getComponent<TransformComponent>(Entity{blockId})) {
        center = t->world.position;
        halfExtents = t->world.scale * 0.5f;
    }

    if (block->bodyId != physics::kInvalidBody) {
        m_physics.removeBody(block->bodyId);
        block->bodyId = physics::kInvalidBody;
    }

    spawnFragments(world, center, halfExtents, block->material, impulse);
    m_particles.emit(render::vfx::ParticleType::RockDust, impactPoint, {0.0f, 2.0f, 0.0f},
                     static_cast<uint32_t>(4 + impulse / 5.0f));
    m_particles.emit(render::vfx::ParticleType::RockDebris, impactPoint, {0.0f, 1.0f, 0.0f}, 6);

    const float volume = std::min(1.0f, impulse / 30.0f);
    m_audio.playSoundFile(impulse > 25.0f ? "assets/stone_siege/audio/rock_impact_heavy.wav"
                                          : "assets/stone_siege/audio/rock_impact_light.wav",
                          volume);
    m_cinematic.beginImpactReplay(impactPoint);

    if (auto* score = findScore(world)) {
        score->score += block->scoreValue;
        score->blocksDestroyed++;
    }
    for (const EntityId hid : world.components<StoneHudComponent>().entities()) {
        if (auto* hud = world.components<StoneHudComponent>().get(hid)) {
            hud->hitMarkerFlash = 0.3f;
            break;
        }
    }

    world.removeComponent<MeshComponent>(Entity{blockId});
}

void DestructionSystem::breakTarget(World& world, EntityId targetId, const math::Vec3& impactPoint) {
    auto* target = world.getComponent<StoneTargetComponent>(Entity{targetId});
    if (!target || target->destroyed) return;

    target->destroyed = true;
    target->health = 0.0f;

    if (target->bodyId != physics::kInvalidBody) {
        m_physics.setBodyMotionDynamic(target->bodyId);
        m_physics.applyImpulse(target->bodyId, {0.0f, 5.0f, 0.0f});
    }

    m_particles.emit(render::vfx::ParticleType::RockDust, impactPoint, {0.0f, 3.0f, 0.0f}, 10);
    m_audio.playSoundFile("assets/stone_siege/audio/target_hit.wav", 0.9f);
    m_cinematic.beginImpactReplay(impactPoint);

    if (auto* score = findScore(world)) {
        score->score += static_cast<int>(target->scoreValue);
        score->targetsDestroyed++;
    }
}

void DestructionSystem::handleExplosion(World& world, EntityId stoneId, const math::Vec3& center, float damage) {
    constexpr float kRadius = 4.0f;
    m_particles.emit(render::vfx::ParticleType::RockDust, center, {0.0f, 5.0f, 0.0f}, 20);
    m_particles.emit(render::vfx::ParticleType::Smoke, center, {0.0f, 3.0f, 0.0f}, 12);
    m_audio.playSoundFile("assets/stone_siege/audio/structure_collapse.wav", 1.0f);
    m_cinematic.beginImpactReplay(center);

    for (const EntityId id : world.components<DestructibleBlockComponent>().entities()) {
        auto* block = world.components<DestructibleBlockComponent>().get(id);
        if (!block || block->broken) continue;
        if (auto* t = world.components<TransformComponent>().get(id)) {
            const float dist = glm::length(t->world.position - center);
            if (dist < kRadius) {
                breakBlock(world, id, t->world.position, damage * (1.0f - dist / kRadius));
            }
        }
    }
    for (const EntityId id : world.components<StoneTargetComponent>().entities()) {
        auto* target = world.components<StoneTargetComponent>().get(id);
        if (!target || target->destroyed) continue;
        if (auto* t = world.components<TransformComponent>().get(id)) {
            const float dist = glm::length(t->world.position - center);
            if (dist < kRadius) {
                target->health -= damage * (1.0f - dist / kRadius);
                if (target->health <= 0.0f) breakTarget(world, id, t->world.position);
            }
        }
    }

    if (auto* stone = world.getComponent<ThrowableStoneComponent>(Entity{stoneId})) {
        stone->active = false;
    }
    world.destroy(Entity{stoneId});
}

void DestructionSystem::handleSplitStone(World& world, EntityId stoneId, const math::Vec3& center, float impulse) {
    const auto* stone = world.getComponent<ThrowableStoneComponent>(Entity{stoneId});
    if (!stone) return;

    for (int i = 0; i < 3 && m_dynamicBodyCount < kMaxDynamicBodies; ++i) {
        const Entity frag = world.create();
        world.addComponent<TransformComponent>(frag);
        if (auto* t = world.getComponent<TransformComponent>(frag)) {
            t->world.position = center;
            t->world.scale = math::Vec3(0.2f);
        }
        world.addComponent<MeshComponent>(frag, MeshComponent{.meshPath = "assets/stone_siege/meshes/rocks/rock_pebble.gltf"});
        world.addComponent<ThrowableStoneComponent>(frag, ThrowableStoneComponent{
            .stoneType = StoneType::Pebble,
            .mass = 1.0f,
            .damage = 8.0f,
            .breakThreshold = 6.0f,
            .radius = 0.12f,
            .active = true,
        });

        const physics::BodyId bodyId = m_physics.createSphereBody({
            .position = center,
            .mass = 1.0f,
            .dynamic = true,
            .layer = physics::CollisionLayer::Stone,
        }, 0.12f);
        world.addComponent<RigidBodyComponent>(frag, RigidBodyComponent{.bodyId = bodyId});
        const math::Vec3 dir = math::normalize(math::Vec3(static_cast<float>(i - 1), 0.5f, 0.3f * i));
        m_physics.applyImpulse(bodyId, dir * impulse * 0.3f);
        ++m_dynamicBodyCount;
    }

    if (auto* s = world.getComponent<ThrowableStoneComponent>(Entity{stoneId})) {
        s->active = false;
    }
    world.destroy(Entity{stoneId});
}

void DestructionSystem::update(World& world, float dt) {
    (void)dt;
    m_dynamicBodyCount = static_cast<int>(world.components<RigidBodyComponent>().entities().size());

    std::vector<physics::ContactEvent> contacts;
    m_physics.drainContactEvents(contacts);

    for (const physics::ContactEvent& contact : contacts) {
        const EntityId entityA = findEntityByBody(world, contact.bodyA);
        const EntityId entityB = findEntityByBody(world, contact.bodyB);
        if (entityA == 0 && entityB == 0) continue;

        EntityId stoneId = 0;
        EntityId otherId = 0;
        if (world.getComponent<ThrowableStoneComponent>(Entity{entityA})) {
            stoneId = entityA;
            otherId = entityB;
        } else if (world.getComponent<ThrowableStoneComponent>(Entity{entityB})) {
            stoneId = entityB;
            otherId = entityA;
        }

        if (stoneId != 0) {
            auto* stone = world.getComponent<ThrowableStoneComponent>(Entity{stoneId});
            if (!stone || !stone->active) continue;

            if (stone->explosive && contact.impulse > 5.0f) {
                handleExplosion(world, stoneId, contact.point, stone->damage);
                continue;
            }
            if (stone->splitOnImpact && contact.impulse > 8.0f) {
                handleSplitStone(world, stoneId, contact.point, contact.impulse);
                continue;
            }
        }

        const float effectiveImpulse = contact.impulse;
        if (otherId != 0) {
            if (auto* block = world.getComponent<DestructibleBlockComponent>(Entity{otherId})) {
                if (!block->broken && effectiveImpulse >= block->breakImpulse) {
                    breakBlock(world, otherId, contact.point, effectiveImpulse);
                } else if (!block->broken) {
                    block->health -= effectiveImpulse * 0.5f;
                    if (block->health <= 0.0f) {
                        breakBlock(world, otherId, contact.point, effectiveImpulse);
                    }
                }
            }
            if (auto* target = world.getComponent<StoneTargetComponent>(Entity{otherId})) {
                if (!target->destroyed) {
                    const float dmg = stoneId != 0
                        ? world.getComponent<ThrowableStoneComponent>(Entity{stoneId})->damage * 0.1f
                        : effectiveImpulse;
                    target->health -= dmg;
                    if (target->health <= 0.0f) {
                        breakTarget(world, otherId, contact.point);
                    }
                }
            }
        }
    }
}

} // namespace engine::ecs::systems
