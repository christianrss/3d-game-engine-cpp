#include "scene_setup.hpp"

#include "engine/core/log.hpp"
#include "engine/ecs/components.hpp"
#include "engine/math/orbital.hpp"
#include "engine/math/terrain_height.hpp"

#include <cmath>
#include <cstddef>

namespace game::moon {

namespace ecs = engine::ecs;
namespace physics = engine::physics;
namespace math = engine::math;
namespace core = engine::core;

namespace {

void spawnProp(engine::ecs::World& world, const std::string& meshPath, const math::Vec3& pos,
               const math::Vec3& scale = {1.0f, 1.0f, 1.0f}) {
    const ecs::Entity prop = world.create();
    world.addComponent<ecs::TransformComponent>(prop, ecs::TransformComponent{
        .world = {.position = pos, .scale = scale},
    });
    world.addComponent<ecs::MeshComponent>(prop, ecs::MeshComponent{.meshPath = meshPath});
}

void spawnDrone(engine::ecs::World& world, const math::Vec3& patrolCenter, float patrolRadius,
                float hoverHeight = 1.6f) {
    const ecs::Entity drone = world.create();
    const float y = math::sampleTerrainHeight(patrolCenter.x, patrolCenter.z) + hoverHeight + 0.6f;
    world.addComponent<ecs::TransformComponent>(drone, ecs::TransformComponent{
        .world = {.position = {patrolCenter.x, y, patrolCenter.z}, .scale = {2.2f, 2.2f, 2.2f}},
    });
    world.addComponent<ecs::MeshComponent>(drone, ecs::MeshComponent{
        .meshPath = "assets/meshes/hostile_drone.gltf",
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
                const math::Vec3& scale = {1.0f, 1.0f, 1.0f}, float yOffset = 0.0f) {
    const float y = math::sampleTerrainHeight(x, z) + yOffset;
    spawnProp(world, meshPath, {x, y, z}, scale);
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
        .meshPath = "assets/meshes/lunar_surface.gltf",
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
        .meshPath = "assets/meshes/fps_arm_weapon.gltf",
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
        .world = {.position = {14.0f, math::sampleTerrainHeight(14.0f, 6.0f) + 1.0f, 6.0f}},
    });
    world.addComponent<ecs::MeshComponent>(ctx.lander, ecs::MeshComponent{
        .meshPath = "assets/meshes/lunar_lander.gltf",
    });
    world.addComponent<ecs::VehicleComponent>(ctx.lander);

    spawnCover(world, "assets/meshes/supply_crate.gltf", 10.0f, 10.0f);
    spawnCover(world, "assets/meshes/supply_crate.gltf", -8.0f, 12.0f, {0.9f, 0.9f, 0.9f});
    spawnCover(world, "assets/meshes/supply_crate.gltf", 6.0f, 18.0f, {1.1f, 1.1f, 1.1f});
    spawnCover(world, "assets/meshes/concrete_barrier.gltf", -5.0f, 8.0f, {1.0f, 1.0f, 1.0f});
    spawnCover(world, "assets/meshes/concrete_barrier.gltf", 5.0f, 8.0f, {1.0f, 1.0f, 1.0f});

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
        .meshPath = "assets/meshes/earth.gltf",
    });

    // --- Zona Bravo: corredor de combate com cobertura tática ---
    spawnCover(world, "assets/meshes/combat_bunker.gltf", -12.0f, -8.0f, {1.0f, 1.0f, 1.0f});
    spawnCover(world, "assets/meshes/combat_bunker.gltf", 12.0f, -22.0f, {1.0f, 1.0f, 1.0f});
    spawnCover(world, "assets/meshes/concrete_barrier.gltf", -6.0f, -2.0f);
    spawnCover(world, "assets/meshes/concrete_barrier.gltf", 6.0f, -6.0f);
    spawnCover(world, "assets/meshes/concrete_barrier.gltf", -8.0f, -14.0f);
    spawnCover(world, "assets/meshes/concrete_barrier.gltf", 8.0f, -18.0f);
    spawnCover(world, "assets/meshes/concrete_barrier.gltf", 0.0f, -26.0f);
    spawnCover(world, "assets/meshes/concrete_barrier.gltf", -10.0f, -32.0f);
    spawnCover(world, "assets/meshes/concrete_barrier.gltf", 10.0f, -36.0f);
    spawnCover(world, "assets/meshes/supply_crate.gltf", -4.0f, -10.0f);
    spawnCover(world, "assets/meshes/supply_crate.gltf", 4.0f, -20.0f, {1.2f, 1.2f, 1.2f});
    spawnCover(world, "assets/meshes/supply_crate.gltf", -14.0f, -28.0f, {0.85f, 0.85f, 0.85f});
    spawnCover(world, "assets/meshes/supply_crate.gltf", 14.0f, -30.0f);

    // --- Zona Charlie: relay + antena (objetivo final) ---
    const math::Vec3 relayPos{-38.0f, math::sampleTerrainHeight(-38.0f, 28.0f), 28.0f};
    spawnProp(world, "assets/meshes/relay_tower.gltf", relayPos, {1.0f, 1.0f, 1.0f});
    spawnCover(world, "assets/meshes/comm_antenna.gltf", -32.0f, 22.0f, {1.0f, 1.0f, 1.0f});
    spawnCover(world, "assets/meshes/combat_bunker.gltf", -44.0f, 32.0f, {0.9f, 0.9f, 0.9f});
    spawnCover(world, "assets/meshes/concrete_barrier.gltf", -30.0f, 30.0f);
    spawnCover(world, "assets/meshes/concrete_barrier.gltf", -46.0f, 24.0f);
    spawnCover(world, "assets/meshes/supply_crate.gltf", -36.0f, 34.0f);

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
        spawnProp(world, "assets/meshes/rock_boulder.gltf", {spot.x, y, spot.z}, {scale, scale * 0.7f, scale});
    }

    // Drones por zona: Alpha(2) + Bravo(3) + Charlie(3) = 8
    spawnDrone(world, {10.0f, 0.0f, 2.0f}, 6.0f, 1.4f);
    spawnDrone(world, {-12.0f, 0.0f, 4.0f}, 7.0f, 1.5f);
    spawnDrone(world, {0.0f, 0.0f, -16.0f}, 9.0f, 2.0f);
    spawnDrone(world, {-18.0f, 0.0f, -24.0f}, 8.0f, 1.8f);
    spawnDrone(world, {16.0f, 0.0f, -30.0f}, 8.5f, 2.2f);
    spawnDrone(world, {-38.0f, 0.0f, 20.0f}, 10.0f, 2.4f);
    spawnDrone(world, {-28.0f, 0.0f, 34.0f}, 9.0f, 2.0f);
    spawnDrone(world, {-48.0f, 0.0f, 26.0f}, 8.0f, 2.6f);

    camera.position = {kSpawnX, spawnY + 1.7f, kSpawnZ};
    camera.yaw = -math::radians(90.0f);
    camera.pitch = -0.15f;
    core::Log::info("Cena Moon Ops — zonas Alpha/Bravo/Charlie, 8 drones, cobertura tática");
}

} // namespace game::moon
