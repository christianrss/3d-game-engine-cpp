#include "scene_setup.hpp"

#include "engine/core/log.hpp"
#include "engine/ecs/components.hpp"

#include <filesystem>
#include <glm/gtc/quaternion.hpp>

namespace game::urban {

namespace {

constexpr const char* kPlayerMesh = "assets/urban/meshes/cesium_man.glb";
constexpr const char* kPlayerCarMesh = "assets/urban/meshes/kenney/sedan.glb";
constexpr const char* kNpcCarMesh = "assets/urban/meshes/kenney/suv.glb";

engine::ecs::Entity spawnProp(engine::ecs::World& world, const std::string& mesh,
                              const engine::math::Vec3& pos, const engine::math::Vec3& scale,
                              float rotY = 0.0f) {
    const engine::ecs::Entity e = world.create();
    world.addComponent<engine::ecs::TransformComponent>(e, engine::ecs::TransformComponent{});
    if (auto* t = world.getComponent<engine::ecs::TransformComponent>(e)) {
        t->world.position = pos;
        t->world.scale = scale;
        t->world.rotation = glm::angleAxis(rotY, engine::math::Vec3(0.0f, 1.0f, 0.0f));
    }
    world.addComponent<engine::ecs::MeshComponent>(e, engine::ecs::MeshComponent{.meshPath = mesh});
    return e;
}

} // namespace

void setupUrbanScene(engine::ecs::World& world, engine::physics::PhysicsWorld& physics,
                     engine::math::Camera& camera, const engine::world::CityLayout& layout,
                     UrbanSceneContext& out) {
    world.registerComponent<engine::ecs::TransformComponent>();
    world.registerComponent<engine::ecs::MeshComponent>();
    world.registerComponent<engine::ecs::CharacterControllerComponent>();
    world.registerComponent<engine::ecs::GroundVehicleComponent>();
    world.registerComponent<engine::ecs::TrafficAgentComponent>();
    world.registerComponent<engine::ecs::PedestrianAgentComponent>();
    world.registerComponent<engine::ecs::UrbanHudComponent>();
    world.registerComponent<engine::ecs::PlayerTag>();
    world.registerComponent<engine::ecs::NpcTag>();
    world.registerComponent<engine::ecs::EnemyTag>();

    physics.setGravity({0.0f, -9.81f, 0.0f});

    out.groundBody = physics.createBoxBody({
        .position = {0.0f, -0.5f, 0.0f},
        .halfExtents = {500.0f, 0.5f, 500.0f},
        .dynamic = false,
    });

    for (const auto& tile : layout.roadTiles) {
        if (!std::filesystem::exists(tile.mesh)) continue;
        spawnProp(world, tile.mesh, tile.position, {1.0f, 1.0f, 1.0f}, tile.rotationY);
    }
    for (const auto& building : layout.buildings) {
        if (!std::filesystem::exists(building.mesh)) continue;
        spawnProp(world, building.mesh, building.position, building.scale, building.rotationY);
        physics.createBoxBody({
            .position = {building.position.x, building.scale.y * 2.0f, building.position.z},
            .halfExtents = {building.scale.x * 2.0f, building.scale.y * 2.0f, building.scale.z * 2.0f},
            .dynamic = false,
        });
    }

    out.player = world.create();
    world.addComponent<engine::ecs::PlayerTag>(out.player);
    world.addComponent<engine::ecs::TransformComponent>(out.player);
    world.addComponent<engine::ecs::MeshComponent>(out.player, engine::ecs::MeshComponent{.meshPath = kPlayerMesh});
    world.addComponent<engine::ecs::CharacterControllerComponent>(out.player);
    world.addComponent<engine::ecs::UrbanHudComponent>(out.player);

    out.playerBody = physics.createCapsuleBody({
        .position = {0.0f, 1.0f, 20.0f},
        .halfExtents = {0.35f, 0.9f, 0.35f},
        .mass = 75.0f,
    });

    if (auto* playerTransform = world.getComponent<engine::ecs::TransformComponent>(out.player)) {
        playerTransform->world.position = {0.0f, 0.1f, 20.0f};
    }
    camera.position = {0.0f, 1.75f, 20.0f};
    camera.yaw = 3.14159265f;
    camera.pitch = -0.1f;

    out.playerVehicle = world.create();
    world.addComponent<engine::ecs::TransformComponent>(out.playerVehicle);
    world.addComponent<engine::ecs::MeshComponent>(out.playerVehicle, engine::ecs::MeshComponent{.meshPath = kPlayerCarMesh});
    auto& playerVehicle = world.addComponent<engine::ecs::GroundVehicleComponent>(out.playerVehicle);
    playerVehicle.playerControlled = true;
    playerVehicle.bodyId = physics.createDynamicBoxBody({
        .position = {8.0f, 0.55f, 20.0f},
        .halfExtents = {1.0f, 0.55f, 2.0f},
        .mass = 1200.0f,
    });
    if (auto* vt = world.getComponent<engine::ecs::TransformComponent>(out.playerVehicle)) {
        vt->world.position = {8.0f, 0.0f, 20.0f};
    }

    int trafficIndex = 0;
    for (const auto& road : layout.roads) {
        if (road.points.size() < 2) continue;
        for (int i = 0; i < 2; ++i) {
            const engine::ecs::Entity car = world.create();
            world.addComponent<engine::ecs::NpcTag>(car);
            world.addComponent<engine::ecs::TransformComponent>(car);
            world.addComponent<engine::ecs::MeshComponent>(car, engine::ecs::MeshComponent{.meshPath = kNpcCarMesh});
            auto& vehicle = world.addComponent<engine::ecs::GroundVehicleComponent>(car);
            const float t = static_cast<float>(i) * 0.5f;
            const engine::math::Vec3 start = road.points.front() + (road.points.back() - road.points.front()) * t;
            vehicle.bodyId = physics.createDynamicBoxBody({
                .position = {start.x, 0.55f, start.z},
                .halfExtents = {1.0f, 0.55f, 2.0f},
                .mass = 1100.0f,
            });
            auto& agent = world.addComponent<engine::ecs::TrafficAgentComponent>(car);
            agent.waypoints = road.points;
            agent.waypointIndex = static_cast<std::size_t>(i);
            agent.cruiseSpeed = vehicle.maxSpeed * 0.5f;
            if (auto* ct = world.getComponent<engine::ecs::TransformComponent>(car)) {
                ct->world.position = {start.x, 0.0f, start.z};
            }
            ++trafficIndex;
        }
    }

    int pedIndex = 0;
    for (const auto& sidewalk : layout.sidewalks) {
        for (int i = 0; i < 5; ++i) {
            const engine::ecs::Entity ped = world.create();
            world.addComponent<engine::ecs::NpcTag>(ped);
            world.addComponent<engine::ecs::TransformComponent>(ped);
            world.addComponent<engine::ecs::MeshComponent>(ped, engine::ecs::MeshComponent{.meshPath = kPlayerMesh});
            auto& agent = world.addComponent<engine::ecs::PedestrianAgentComponent>(ped);
            agent.waypoints = sidewalk.points;
            agent.waypointIndex = static_cast<std::size_t>(i % sidewalk.points.size());
            const engine::math::Vec3 start = sidewalk.points[agent.waypointIndex];
            if (auto* pt = world.getComponent<engine::ecs::TransformComponent>(ped)) {
                pt->world.position = start + engine::math::Vec3{static_cast<float>(pedIndex), 0.0f, 0.0f};
            }
            ++pedIndex;
        }
    }

    engine::core::Log::info("Urban scene: player, 1 carro, {} trânsito, {} pedestres",
                    trafficIndex, pedIndex);
}

} // namespace game::urban
