#include "stone_throw_system.hpp"

#include "engine/audio/audio_system.hpp"
#include "engine/ecs/components.hpp"
#include "engine/ecs/entity.hpp"
#include "engine/render/vfx/particle_system.hpp"

#include <cmath>
#include <glm/glm.hpp>
#include <random>

namespace engine::ecs::systems {

namespace {

constexpr float kMaxChargeTime = 1.5f;
constexpr float kGravity = -9.81f;

std::mt19937& rng() {
    static std::mt19937 gen{12345};
    return gen;
}

} // namespace

const StoneTypeDef& getStoneTypeDef(StoneType type) {
    static const StoneTypeDef kDefs[] = {
        {StoneType::Pebble, 1.5f, 0.15f, 10.0f, 8.0f, 8.0f, 18.0f,
         "assets/stone_siege/meshes/rocks/rock_pebble.gltf", false, false},
        {StoneType::Boulder, 5.0f, 0.35f, 25.0f, 15.0f, 12.0f, 35.0f,
         "assets/meshes/rock_boulder.gltf", false, false},
        {StoneType::Granite, 12.0f, 0.45f, 45.0f, 25.0f, 15.0f, 45.0f,
         "assets/stone_siege/meshes/rocks/rock_granite.gltf", false, false},
        {StoneType::Split, 4.0f, 0.3f, 20.0f, 12.0f, 10.0f, 30.0f,
         "assets/stone_siege/meshes/rocks/rock_split.gltf", true, false},
        {StoneType::Explosive, 8.0f, 0.4f, 80.0f, 10.0f, 18.0f, 50.0f,
         "assets/stone_siege/meshes/rocks/rock_explosive.gltf", false, true},
    };
    const int idx = std::clamp(static_cast<int>(type), 0, static_cast<int>(StoneType::Count) - 1);
    return kDefs[idx];
}

StoneThrowSystem::StoneThrowSystem(platform::InputMap& input, physics::PhysicsWorld& physics, math::Camera& camera,
                                   math::CinematicCamera& cinematic, audio::AudioSystem& audio,
                                   render::vfx::ParticleSystem& particles, Entity playerEntity)
    : m_input(input)
    , m_physics(physics)
    , m_camera(camera)
    , m_cinematic(cinematic)
    , m_audio(audio)
    , m_particles(particles)
    , m_playerEntity(playerEntity) {}

void StoneThrowSystem::selectStoneType(World& world, int typeIndex) {
    auto* inv = world.getComponent<StoneInventoryComponent>(m_playerEntity);
    if (!inv) return;
    inv->selectedType = std::clamp(typeIndex, 0, static_cast<int>(StoneType::Count) - 1);
    if (auto* hud = world.getComponent<StoneHudComponent>(m_playerEntity)) {
        hud->selectedStone = inv->selectedType;
    }
}

const StoneTypeDef& StoneThrowSystem::currentDef(World& world) const {
    const auto* inv = world.getComponent<StoneInventoryComponent>(m_playerEntity);
    const int type = inv ? inv->selectedType : static_cast<int>(StoneType::Boulder);
    return getStoneTypeDef(static_cast<StoneType>(type));
}

void StoneThrowSystem::updateTrajectoryPreview(const math::Camera& camera, float force) {
    m_trajectoryPoints.clear();
    const math::Vec3 start = camera.position + camera.forward() * 0.8f;
    math::Vec3 vel = camera.forward() * force;
    math::Vec3 pos = start;
    const float step = 0.08f;
    for (int i = 0; i < 40; ++i) {
        m_trajectoryPoints.push_back(pos);
        vel.y += kGravity * step;
        pos += vel * step;
        if (pos.y < 0.0f) break;
    }
}

void StoneThrowSystem::spawnStone(World& world, float force) {
    auto* inv = world.getComponent<StoneInventoryComponent>(m_playerEntity);
    if (!inv || inv->remaining <= 0) return;
    if (m_activeStone.id != 0) return;

    const StoneTypeDef& def = currentDef(world);
    const math::Vec3 spawnPos = m_camera.position + m_camera.forward() * 0.8f + m_camera.up() * -0.2f;

    const Entity stone = world.create();
    world.addComponent<TransformComponent>(stone);
    if (auto* t = world.getComponent<TransformComponent>(stone)) {
        t->world.position = spawnPos;
        t->world.scale = math::Vec3(def.radius * 2.0f);
    }
    world.addComponent<MeshComponent>(stone, MeshComponent{.meshPath = def.meshPath});
    world.addComponent<ThrowableStoneComponent>(stone, ThrowableStoneComponent{
        .stoneType = def.type,
        .mass = def.mass,
        .damage = def.damage,
        .breakThreshold = def.breakThreshold,
        .radius = def.radius,
        .active = true,
        .splitOnImpact = def.splitOnImpact,
        .explosive = def.explosive,
    });

    const physics::BodyId bodyId = m_physics.createSphereBody({
        .position = spawnPos,
        .mass = def.mass,
        .dynamic = true,
        .layer = physics::CollisionLayer::Stone,
        .friction = 0.7f,
        .restitution = 0.15f,
    }, def.radius);

    if (auto* stoneComp = world.getComponent<ThrowableStoneComponent>(stone)) {
        stoneComp->bodyId = bodyId;
    }
    world.addComponent<RigidBodyComponent>(stone, RigidBodyComponent{
        .bodyId = bodyId,
        .dynamic = true,
        .mass = def.mass,
    });

    const math::Vec3 impulse = m_camera.forward() * force;
    m_physics.applyImpulse(bodyId, impulse);

    std::uniform_real_distribution<float> spin(-2.0f, 2.0f);
    m_physics.applyAngularImpulse(bodyId, {spin(rng()), spin(rng()), spin(rng())});

    inv->remaining--;
    if (auto* hud = world.getComponent<StoneHudComponent>(m_playerEntity)) {
        hud->stonesRemaining = inv->remaining;
        hud->chargePower = 0.0f;
        hud->charging = false;
    }

    m_audio.playSoundFile("assets/stone_siege/audio/rock_throw.wav", 0.8f);
    m_cinematic.beginLaunchFollow(spawnPos);
    m_activeStone = stone;
}

void StoneThrowSystem::update(World& world, float dt) {
    if (m_input.wasActionPressed(platform::Action::SelectStone1)) selectStoneType(world, 0);
    if (m_input.wasActionPressed(platform::Action::SelectStone2)) selectStoneType(world, 1);
    if (m_input.wasActionPressed(platform::Action::SelectStone3)) selectStoneType(world, 2);
    if (m_input.wasActionPressed(platform::Action::SelectStone4)) selectStoneType(world, 3);
    if (m_input.wasActionPressed(platform::Action::SelectStone5)) selectStoneType(world, 4);

    const float scroll = m_input.scrollDelta();
    if (scroll != 0.0f) {
        auto* inv = world.getComponent<StoneInventoryComponent>(m_playerEntity);
        if (inv) {
            const int delta = scroll > 0.0f ? -1 : 1;
            selectStoneType(world, (inv->selectedType + delta + static_cast<int>(StoneType::Count)) %
                                       static_cast<int>(StoneType::Count));
        }
    }

    const StoneTypeDef& def = currentDef(world);
    const bool charging = m_input.isActionDown(platform::Action::Throw) && m_activeStone.id == 0;
    const bool released = m_wasCharging && !charging;

    if (charging) {
        m_chargeTime = std::min(kMaxChargeTime, m_chargeTime + dt);
        const float t = m_chargeTime / kMaxChargeTime;
        const float force = def.minForce + (def.maxForce - def.minForce) * t;
        updateTrajectoryPreview(m_camera, force);
        if (auto* hud = world.getComponent<StoneHudComponent>(m_playerEntity)) {
            hud->charging = true;
            hud->chargePower = t;
        }
    } else {
        m_trajectoryPoints.clear();
        if (auto* hud = world.getComponent<StoneHudComponent>(m_playerEntity)) {
            hud->charging = false;
        }
    }

    if (released) {
        const float t = m_chargeTime / kMaxChargeTime;
        const float force = def.minForce + (def.maxForce - def.minForce) * std::max(t, 0.15f);
        spawnStone(world, force);
        m_chargeTime = 0.0f;
    } else if (!charging) {
        m_chargeTime = 0.0f;
    }
    m_wasCharging = charging;

    if (m_activeStone.id != 0) {
        auto* stoneComp = world.getComponent<ThrowableStoneComponent>(m_activeStone);
        if (!stoneComp || !stoneComp->active) {
            m_activeStone = {};
        } else {
            stoneComp->lifetime += dt;
            if (auto* t = world.getComponent<TransformComponent>(m_activeStone)) {
                m_particles.emit(render::vfx::ParticleType::StoneTrail, t->world.position,
                                 m_physics.getBodyVelocity(stoneComp->bodyId) * -0.05f, 1);
            }
            const math::Vec3 vel = m_physics.getBodyVelocity(stoneComp->bodyId);
            if (stoneComp->lifetime > 15.0f || (stoneComp->lifetime > 1.0f && glm::length(vel) < 0.05f)) {
                stoneComp->active = false;
                m_activeStone = {};
            }
        }
    }
}

} // namespace engine::ecs::systems
