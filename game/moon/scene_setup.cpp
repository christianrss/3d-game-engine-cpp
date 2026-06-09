#include "scene_setup.hpp"

#include "engine/core/log.hpp"
#include "engine/ecs/components.hpp"
#include "engine/math/orbital.hpp"

namespace game::moon {

namespace ecs = engine::ecs;
namespace physics = engine::physics;
namespace math = engine::math;
namespace core = engine::core;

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
    world.registerComponent<ecs::PlayerTag>();

    physics.setGravity({0.0f, -math::kLunarGravity, 0.0f});

    // Superfície lunar (placeholder mesh — substituir por NASA glTF 4K+)
    ctx.moonSurface = world.create();
    world.addComponent<ecs::TransformComponent>(ctx.moonSurface);
    world.addComponent<ecs::MeshComponent>(ctx.moonSurface, ecs::MeshComponent{
        .meshPath = "assets/meshes/lunar_surface.gltf",
        .materialPath = "assets/materials/regolith_pbr.json",
    });

    physics.createBoxBody({
        .position = {0.0f, -0.5f, 0.0f},
        .halfExtents = {500.0f, 0.5f, 500.0f},
        .dynamic = false,
    });

    // Jogador FPS
    ctx.player = world.create();
    world.addComponent<ecs::PlayerTag>(ctx.player);
    world.addComponent<ecs::TransformComponent>(ctx.player, ecs::TransformComponent{
        .local = {.position = {0.0f, 2.0f, 10.0f}},
        .world = {.position = {0.0f, 2.0f, 10.0f}},
    });
    world.addComponent<ecs::CharacterControllerComponent>(ctx.player);
    world.addComponent<ecs::HudStateComponent>(ctx.player);
    world.addComponent<ecs::WeaponComponent>(ctx.player);
    world.addComponent<ecs::ViewModelComponent>(ctx.player, ecs::ViewModelComponent{
        .meshPath = "assets/meshes/fps_arm_weapon.gltf",
        .animationIdle = "idle_low_g",
        .animationFire = "fire",
        .animationReload = "reload",
        .currentAnimation = "idle_low_g",
    });

    ctx.playerBody = physics.createCapsuleBody({
        .position = {0.0f, 2.0f, 10.0f},
        .halfExtents = {0.35f, 0.9f, 0.35f},
        .mass = 80.0f,
    });

    // Câmera
    const ecs::Entity camEntity = world.create();
    world.addComponent<ecs::CameraComponent>(camEntity, ecs::CameraComponent{.camera = camera, .active = true});

    // Lander entrável
    ctx.lander = world.create();
    world.addComponent<ecs::TransformComponent>(ctx.lander, ecs::TransformComponent{
        .world = {.position = {20.0f, 2.0f, 0.0f}},
    });
    world.addComponent<ecs::MeshComponent>(ctx.lander, ecs::MeshComponent{
        .meshPath = "assets/meshes/lunar_lander.gltf",
    });
    world.addComponent<ecs::VehicleComponent>(ctx.lander);

    // Terra em órbita (visual)
    ctx.earthOrbit = world.create();
    world.addComponent<ecs::TransformComponent>(ctx.earthOrbit, ecs::TransformComponent{
        .world = {.scale = {35.0f, 35.0f, 35.0f}},
    });
    world.addComponent<ecs::OrbitalBodyComponent>(ctx.earthOrbit, ecs::OrbitalBodyComponent{
        .elements = {
            .focusPosition = {0.0f, 80.0f, 0.0f},
            .semiMajorAxis = 450.0f,
            .eccentricity = 0.12f,
            .inclination = 0.35f,
            .periodSeconds = 90.0f,
        },
    });
    world.addComponent<ecs::MeshComponent>(ctx.earthOrbit, ecs::MeshComponent{
        .meshPath = "assets/meshes/earth.gltf",
    });

    camera.position = {0.0f, 3.7f, 10.0f};
    camera.yaw = -math::radians(90.0f);
    camera.pitch = -0.15f;
    core::Log::info("Cena Moon Ops configurada — superfície, jogador, lander, órbita");
}

} // namespace game::moon
