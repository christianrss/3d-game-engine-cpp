#include "scene_setup.hpp"

#include "engine/core/log.hpp"
#include "engine/ecs/components.hpp"
#include "engine/math/orbital.hpp"
#include "engine/math/terrain_height.hpp"

#include <cmath>
#include <cstddef>

#include <glm/gtc/quaternion.hpp>

namespace game::moon {

namespace cc0 {
constexpr const char* kViewmodel = "assets/meshes/cc0/damaged_helmet.glb";
constexpr const char* kDrone = "assets/meshes/cc0/challenger_drone.gltf";
constexpr const char* kLander = "assets/meshes/cc0/bob_lander.gltf";
constexpr const char* kCrate = "assets/meshes/cc0/supply_crate.glb";
constexpr const char* kLantern = "assets/meshes/cc0/relay_lantern.glb";
constexpr const char* kBunker = "assets/meshes/cc0/combat_boombox.glb";
constexpr const char* kSurface = "assets/meshes/lunar_surface.gltf";
constexpr const char* kEarth = "assets/meshes/earth.gltf";
constexpr const char* kRock = "assets/meshes/rock_boulder.gltf";
} // namespace cc0

namespace ecs = engine::ecs;
namespace physics = engine::physics;
namespace math = engine::math;
namespace core = engine::core;

namespace {

void spawnProp(engine::ecs::World& world, const std::string& meshPath, const math::Vec3& pos,
               const math::Vec3& scale = {1.0f, 1.0f, 1.0f},
               const std::string& materialPath = {}) {
    const ecs::Entity prop = world.create();
    world.addComponent<ecs::TransformComponent>(prop, ecs::TransformComponent{
        .world = {.position = pos, .scale = scale},
    });
    world.addComponent<ecs::MeshComponent>(prop, ecs::MeshComponent{
        .meshPath = meshPath,
        .materialPath = materialPath,
    });
}

void spawnDrone(engine::ecs::World& world, const math::Vec3& patrolCenter, float patrolRadius,
                float hoverHeight = 4.0f) {
    const ecs::Entity drone = world.create();
    const float y = math::sampleTerrainHeight(patrolCenter.x, patrolCenter.z) + hoverHeight;
    world.addComponent<ecs::TransformComponent>(drone, ecs::TransformComponent{
        .world = {
            .position = {patrolCenter.x, y, patrolCenter.z},
            .rotation = glm::angleAxis(math::radians(-90.0f), math::Vec3(0.0f, 1.0f, 0.0f)),
            .scale = {1.6f, 1.6f, 1.6f},
        },
    });
    world.addComponent<ecs::MeshComponent>(drone, ecs::MeshComponent{
        .meshPath = cc0::kDrone,
    });
    world.addComponent<ecs::TargetComponent>(drone, ecs::TargetComponent{.health = 100.0f, .maxHealth = 100.0f});
    world.addComponent<ecs::DroneComponent>(drone, ecs::DroneComponent{
        .patrolCenter = {patrolCenter.x, y, patrolCenter.z},
        .patrolRadius = patrolRadius,
        .hoverHeight = hoverHeight,
        .orbitPhase = patrolCenter.x * 0.1f + patrolCenter.z * 0.07f,
    });
    world.addComponent<ecs::EnemyTag>(drone);
}

void spawnCover(engine::ecs::World& world, const std::string& meshPath, float x, float z,
                const math::Vec3& scale = {1.0f, 1.0f, 1.0f}, float yOffset = 0.0f,
                const std::string& materialPath = {}) {
    const float y = math::sampleTerrainHeight(x, z) + yOffset;
    spawnProp(world, meshPath, {x, y, z}, scale, materialPath);
}

} // namespace

void setupMoonScene(engine::ecs::World& world, engine::physics::PhysicsWorld& physics,
                    engine::math::Camera& camera, MoonSceneContext& ctx) {
    world.registerComponent<ecs::TransformComponent>();
    world.registerComponent<ecs::CameraComponent>();
    world.registerComponent<ecs::MeshComponent>();
    world.registerComponent<ecs::OrbitalBodyComponent>();
    world.registerComponent<ecs::RigidBodyComponent>();
    world.registerComponent<ecs::CharacterControllerComponent>();
    world.registerComponent<ecs::VehicleComponent>();
    world.registerComponent<ecs::WeaponComponent>();
    world.registerComponent<ecs::ProjectileComponent>();
    world.registerComponent<ecs::ViewModelComponent>();
    world.registerComponent<ecs::HudStateComponent>();
    world.registerComponent<ecs::TargetComponent>();
    world.registerComponent<ecs::DroneComponent>();
    world.registerComponent<ecs::PlayerTag>();
    world.registerComponent<ecs::EnemyTag>();

    physics.setGravity({0.0f, -math::kLunarGravity, 0.0f});

    ctx.moonSurface = world.create();
    world.addComponent<ecs::TransformComponent>(ctx.moonSurface, ecs::TransformComponent{
        .world = {.position = {0.0f, -0.02f, 0.0f}},
    });
    world.addComponent<ecs::MeshComponent>(ctx.moonSurface, ecs::MeshComponent{
        .meshPath = cc0::kSurface,
        .materialPath = "assets/materials/regolith_pbr.json",
    });

    physics.createBoxBody({
        .position = {0.0f, -0.5f, 0.0f},
        .halfExtents = {500.0f, 0.5f, 500.0f},
        .dynamic = false,
    });

    constexpr float kSpawnX = 0.0f;
    constexpr float kSpawnZ = 14.0f;

    ctx.player = world.create();
    world.addComponent<ecs::PlayerTag>(ctx.player);
    const float spawnY = math::sampleTerrainHeight(kSpawnX, kSpawnZ) + 0.9f;
    world.addComponent<ecs::TransformComponent>(ctx.player, ecs::TransformComponent{
        .local = {.position = {kSpawnX, spawnY, kSpawnZ}},
        .world = {.position = {kSpawnX, spawnY, kSpawnZ}},
    });
    world.addComponent<ecs::CharacterControllerComponent>(ctx.player);
    world.addComponent<ecs::HudStateComponent>(ctx.player, ecs::HudStateComponent{
        .health = 100.0f,
        .maxHealth = 100.0f,
        .shield = 100.0f,
        .maxShield = 100.0f,
    });
    world.addComponent<ecs::WeaponComponent>(ctx.player, ecs::WeaponComponent{.isLaser = true});
    world.addComponent<ecs::ViewModelComponent>(ctx.player, ecs::ViewModelComponent{
        .meshPath = cc0::kViewmodel,
        .animationIdle = "idle_low_g",
        .animationFire = "laser_fire",
        .animationReload = "reload",
        .currentAnimation = "idle_low_g",
    });

    ctx.playerBody = physics.createCapsuleBody({
        .position = {kSpawnX, spawnY + 0.9f, kSpawnZ},
        .halfExtents = {0.35f, 0.9f, 0.35f},
        .mass = 80.0f,
    });

    const ecs::Entity camEntity = world.create();
    world.addComponent<ecs::CameraComponent>(camEntity, ecs::CameraComponent{.camera = camera, .active = true});

    // --- Zona Alpha: LZ de pouso (spawn + lander) ---
    ctx.lander = world.create();
    world.addComponent<ecs::TransformComponent>(ctx.lander, ecs::TransformComponent{
        .world = {
            .position = {14.0f, math::sampleTerrainHeight(14.0f, 6.0f) + 1.0f, 6.0f},
            .rotation = glm::angleAxis(math::radians(35.0f), math::Vec3(0.0f, 1.0f, 0.0f)),
            .scale = {0.55f, 0.55f, 0.55f},
        },
    });
    world.addComponent<ecs::MeshComponent>(ctx.lander, ecs::MeshComponent{
        .meshPath = cc0::kLander,
    });
    world.addComponent<ecs::VehicleComponent>(ctx.lander);

    spawnCover(world, cc0::kCrate, 10.0f, 10.0f, {1.4f, 1.4f, 1.4f});
    spawnCover(world, cc0::kCrate, -8.0f, 12.0f, {1.2f, 1.2f, 1.2f});
    spawnCover(world, cc0::kCrate, 6.0f, 18.0f, {1.5f, 1.5f, 1.5f});
    spawnCover(world, cc0::kCrate, -5.0f, 8.0f, {2.8f, 1.2f, 0.9f});
    spawnCover(world, cc0::kCrate, 5.0f, 8.0f, {2.8f, 1.2f, 0.9f});

    ctx.earthOrbit = world.create();
    world.addComponent<ecs::TransformComponent>(ctx.earthOrbit, ecs::TransformComponent{
        .world = {.scale = {35.0f, 35.0f, 35.0f}},
    });
    world.addComponent<ecs::OrbitalBodyComponent>(ctx.earthOrbit, ecs::OrbitalBodyComponent{
        .elements = {
            .focusPosition = {0.0f, 120.0f, 0.0f},
            .semiMajorAxis = 550.0f,
            .eccentricity = 0.12f,
            .inclination = 0.35f,
            .periodSeconds = 90.0f,
        },
    });
    world.addComponent<ecs::MeshComponent>(ctx.earthOrbit, ecs::MeshComponent{
        .meshPath = cc0::kEarth,
    });

    // --- Zona Bravo: corredor de combate com cobertura tática ---
    spawnCover(world, cc0::kBunker, -12.0f, -8.0f, {1.2f, 1.2f, 1.2f});
    spawnCover(world, cc0::kBunker, 12.0f, -22.0f, {1.2f, 1.2f, 1.2f});
    spawnCover(world, cc0::kCrate, -6.0f, -2.0f, {2.6f, 1.1f, 0.9f});
    spawnCover(world, cc0::kCrate, 6.0f, -6.0f, {2.6f, 1.1f, 0.9f});
    spawnCover(world, cc0::kCrate, -8.0f, -14.0f, {2.6f, 1.1f, 0.9f});
    spawnCover(world, cc0::kCrate, 8.0f, -18.0f, {2.6f, 1.1f, 0.9f});
    spawnCover(world, cc0::kCrate, 0.0f, -26.0f, {2.6f, 1.1f, 0.9f});
    spawnCover(world, cc0::kCrate, -10.0f, -32.0f, {2.6f, 1.1f, 0.9f});
    spawnCover(world, cc0::kCrate, 10.0f, -36.0f, {2.6f, 1.1f, 0.9f});
    spawnCover(world, cc0::kCrate, -4.0f, -10.0f, {1.4f, 1.4f, 1.4f});
    spawnCover(world, cc0::kCrate, 4.0f, -20.0f, {1.5f, 1.5f, 1.5f});
    spawnCover(world, cc0::kCrate, -14.0f, -28.0f, {1.2f, 1.2f, 1.2f});
    spawnCover(world, cc0::kCrate, 14.0f, -30.0f, {1.4f, 1.4f, 1.4f});

    // --- Zona Charlie: relay + antena (objetivo final) ---
    const math::Vec3 relayPos{-38.0f, math::sampleTerrainHeight(-38.0f, 28.0f), 28.0f};
    spawnProp(world, cc0::kLantern, relayPos, {2.2f, 2.2f, 2.2f});
    spawnCover(world, cc0::kLantern, -32.0f, 22.0f, {1.8f, 1.8f, 1.8f});
    spawnCover(world, cc0::kBunker, -44.0f, 32.0f, {1.1f, 1.1f, 1.1f});
    spawnCover(world, cc0::kCrate, -30.0f, 30.0f, {2.4f, 1.0f, 0.9f});
    spawnCover(world, cc0::kCrate, -46.0f, 24.0f, {2.4f, 1.0f, 0.9f});
    spawnCover(world, cc0::kCrate, -36.0f, 34.0f, {1.4f, 1.4f, 1.4f});

    const math::Vec3 rockSpots[] = {
        {12.0f, 0.0f, 18.0f}, {-14.0f, 0.0f, 8.0f}, {30.0f, 0.0f, 5.0f}, {-28.0f, 0.0f, -12.0f},
        {8.0f, 0.0f, -22.0f}, {-8.0f, 0.0f, 32.0f}, {42.0f, 0.0f, -28.0f}, {-35.0f, 0.0f, 5.0f},
        {15.0f, 0.0f, -35.0f}, {-20.0f, 0.0f, -30.0f}, {50.0f, 0.0f, 15.0f}, {-45.0f, 0.0f, -20.0f},
        {5.0f, 0.0f, 40.0f}, {-12.0f, 0.0f, -18.0f}, {28.0f, 0.0f, 38.0f}, {-32.0f, 0.0f, 38.0f},
        {38.0f, 0.0f, -8.0f}, {-50.0f, 0.0f, 10.0f}, {-22.0f, 0.0f, 18.0f}, {18.0f, 0.0f, -40.0f},
    };
    for (std::size_t i = 0; i < std::size(rockSpots); ++i) {
        const math::Vec3& spot = rockSpots[i];
        const float scale = 0.7f + static_cast<float>(i % 5) * 0.22f;
        const float y = math::sampleTerrainHeight(spot.x, spot.z) + 0.25f * scale;
        spawnProp(world, cc0::kRock, {spot.x, y, spot.z}, {scale, scale * 0.7f, scale});
    }

    // Drones por zona: Alpha(2) + Bravo(3) + Charlie(3) = 8
    spawnDrone(world, {10.0f, 0.0f, 2.0f}, 6.0f, 5.0f);
    spawnDrone(world, {-12.0f, 0.0f, 4.0f}, 7.0f, 5.5f);
    spawnDrone(world, {0.0f, 0.0f, -16.0f}, 9.0f, 6.0f);
    spawnDrone(world, {-18.0f, 0.0f, -24.0f}, 8.0f, 5.5f);
    spawnDrone(world, {16.0f, 0.0f, -30.0f}, 8.5f, 6.5f);
    spawnDrone(world, {-38.0f, 0.0f, 20.0f}, 10.0f, 7.0f);
    spawnDrone(world, {-28.0f, 0.0f, 34.0f}, 9.0f, 6.0f);
    spawnDrone(world, {-48.0f, 0.0f, 26.0f}, 8.0f, 7.5f);

    camera.position = {kSpawnX, spawnY + 1.7f, kSpawnZ};
    camera.yaw = -math::radians(90.0f);
    camera.pitch = -0.15f;
    core::Log::info("Cena Moon Ops — zonas Alpha/Bravo/Charlie, 8 drones, cobertura tática");
}

} // namespace game::moon
