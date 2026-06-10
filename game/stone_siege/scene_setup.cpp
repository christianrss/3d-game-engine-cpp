#include "scene_setup.hpp"

#include "engine/core/log.hpp"
#include "engine/ecs/components.hpp"
#include "engine/ecs/systems/destruction_system.hpp"

#include <glm/gtc/quaternion.hpp>
#include <vector>

namespace game::stone_siege {

namespace {

using namespace engine::ecs;
using namespace engine::math;
using namespace engine::physics;
using namespace engine::world;

BlockMaterial parseMaterial(const std::string& name) {
    if (name == "wood") return BlockMaterial::Wood;
    if (name == "glass") return BlockMaterial::Glass;
    if (name == "concrete") return BlockMaterial::Concrete;
    return BlockMaterial::Stone;
}

const char* meshForMaterial(BlockMaterial material) {
    switch (material) {
    case BlockMaterial::Wood: return "assets/stone_siege/meshes/props/block_wood.gltf";
    case BlockMaterial::Glass: return "assets/stone_siege/meshes/props/block_glass.gltf";
    case BlockMaterial::Concrete: return "assets/stone_siege/meshes/props/block_stone.gltf";
    default: return "assets/stone_siege/meshes/props/block_stone.gltf";
    }
}

const char* meshForTarget(const std::string& type) {
    if (type == "crate") return "assets/stone_siege/meshes/props/crate.gltf";
    if (type == "dummy") return "assets/stone_siege/meshes/props/target_dummy.gltf";
    return "assets/stone_siege/meshes/props/barrel.gltf";
}

Entity spawnBlock(World& world, PhysicsWorld& physics, const Vec3& pos, const Vec3& size,
                  BlockMaterial material, float rotY, bool dynamic = false) {
    const Entity e = world.create();
    world.addComponent<TransformComponent>(e);
    if (auto* t = world.getComponent<TransformComponent>(e)) {
        t->world.position = pos;
        t->world.scale = size;
        t->world.rotation = glm::angleAxis(rotY, Vec3(0.0f, 1.0f, 0.0f));
    }
    world.addComponent<MeshComponent>(e, MeshComponent{.meshPath = meshForMaterial(material)});

    const Vec3 half = size * 0.5f;
    BodyId bodyId;
    if (dynamic) {
        bodyId = physics.createDynamicBoxBody({
            .position = pos,
            .halfExtents = half,
            .mass = size.x * size.y * size.z * 2.0f,
            .dynamic = true,
            .layer = CollisionLayer::Structure,
            .friction = 0.9f,
        });
        world.addComponent<RigidBodyComponent>(e, RigidBodyComponent{.bodyId = bodyId});
    } else {
        bodyId = physics.createBoxBody({
            .position = pos,
            .halfExtents = half,
            .dynamic = false,
            .layer = CollisionLayer::Structure,
        });
    }

    world.addComponent<DestructibleBlockComponent>(e, DestructibleBlockComponent{
        .health = 100.0f,
        .maxHealth = 100.0f,
        .material = material,
        .bodyId = bodyId,
        .breakImpulse = systems::materialBreakThreshold(material),
        .scoreValue = systems::materialScoreValue(material),
    });
    return e;
}

void spawnStack(World& world, PhysicsWorld& physics, const StoneStackDef& stack) {
    const BlockMaterial material = parseMaterial(stack.material);
    std::vector<Entity> layerEntities;

    if (stack.pattern == "pyramid_3x3") {
        const float bs = 1.0f;
        for (int row = 0; row < 3; ++row) {
            const int count = 3 - row;
            const float y = stack.origin.y + bs * 0.5f + row * bs;
            std::vector<Entity> rowEntities;
            for (int col = 0; col < count; ++col) {
                const float xOff = (col - (count - 1) * 0.5f) * bs;
                const Vec3 pos = stack.origin + Vec3(xOff, y - stack.origin.y, 0.0f);
                rowEntities.push_back(spawnBlock(world, physics, pos, Vec3(bs), material, 0.0f));
            }
            layerEntities = std::move(rowEntities);
        }
    } else if (stack.pattern == "pyramid_4x4") {
        const float bs = 1.0f;
        for (int row = 0; row < 4; ++row) {
            const int count = 4 - row;
            const float y = stack.origin.y + bs * 0.5f + row * bs;
            std::vector<Entity> rowEntities;
            for (int col = 0; col < count; ++col) {
                const float xOff = (col - (count - 1) * 0.5f) * bs;
                const Vec3 pos = stack.origin + Vec3(xOff, y - stack.origin.y, 0.0f);
                rowEntities.push_back(spawnBlock(world, physics, pos, Vec3(bs), material, 0.0f));
            }
            layerEntities = std::move(rowEntities);
        }
    } else if (stack.pattern == "tower_6") {
        const float bs = 1.0f;
        for (int i = 0; i < 6; ++i) {
            const Vec3 pos = stack.origin + Vec3(0.0f, bs * 0.5f + i * bs, 0.0f);
            const BlockMaterial mat = i >= 4 ? BlockMaterial::Glass : material;
            spawnBlock(world, physics, pos, Vec3(bs), mat, 0.0f);
        }
    }
}

Entity spawnTarget(World& world, PhysicsWorld& physics, const StoneTargetDef& def) {
    const Entity e = world.create();
    world.addComponent<TransformComponent>(e);
    if (auto* t = world.getComponent<TransformComponent>(e)) {
        t->world.position = def.position;
        t->world.scale = Vec3(0.8f, 1.2f, 0.8f);
    }
    world.addComponent<MeshComponent>(e, MeshComponent{.meshPath = meshForTarget(def.type)});

    const BodyId bodyId = physics.createDynamicBoxBody({
        .position = def.position,
        .halfExtents = {0.4f, 0.6f, 0.4f},
        .mass = 15.0f,
        .dynamic = true,
        .layer = CollisionLayer::Target,
    });
    world.addComponent<RigidBodyComponent>(e, RigidBodyComponent{.bodyId = bodyId});
    world.addComponent<StoneTargetComponent>(e, StoneTargetComponent{
        .health = def.health,
        .maxHealth = def.health,
        .scoreValue = def.score,
        .bodyId = bodyId,
    });
    return e;
}

} // namespace

void registerStoneComponents(World& world) {
    world.registerComponent<TransformComponent>();
    world.registerComponent<MeshComponent>();
    world.registerComponent<RigidBodyComponent>();
    world.registerComponent<CharacterControllerComponent>();
    world.registerComponent<StoneInventoryComponent>();
    world.registerComponent<ThrowableStoneComponent>();
    world.registerComponent<DestructibleBlockComponent>();
    world.registerComponent<StoneTargetComponent>();
    world.registerComponent<StoneScoreComponent>();
    world.registerComponent<StoneHudComponent>();
    world.registerComponent<PlayerTag>();
    world.registerComponent<EnemyTag>();
    world.registerComponent<ProjectileComponent>();
    world.registerComponent<ViewModelComponent>();
}

void clearStoneScene(World& world, PhysicsWorld& physics, StoneSceneContext& ctx) {
    const auto alive = world.entities();
    for (const Entity e : alive) {
        world.destroy(e);
    }
    ctx = {};
    (void)physics;
}

std::string levelPathForIndex(int index) {
    static const char* kLevels[] = {
        "assets/stone_siege/levels/level_01_quarry.json",
        "assets/stone_siege/levels/level_02_ruins.json",
        "assets/stone_siege/levels/level_03_tower.json",
        "assets/stone_siege/levels/level_04_canyon.json",
        "assets/stone_siege/levels/level_05_fortress.json",
    };
    const int count = static_cast<int>(sizeof(kLevels) / sizeof(kLevels[0]));
    if (index < 0 || index >= count) return kLevels[0];
    return kLevels[index];
}

void setupStoneLevel(World& world, PhysicsWorld& physics, Camera& camera, const StoneLevel& level,
                     StoneSceneContext& out) {
    registerStoneComponents(world);
    physics.setGravity({0.0f, -9.81f, 0.0f});

    out.groundBody = physics.createBoxBody({
        .position = {0.0f, -0.5f, 0.0f},
        .halfExtents = {level.groundSize.x * 0.5f, 0.5f, level.groundSize.y * 0.5f},
        .dynamic = false,
        .layer = CollisionLayer::Ground,
    });

    const Entity groundVis = world.create();
    world.addComponent<TransformComponent>(groundVis);
    if (auto* t = world.getComponent<TransformComponent>(groundVis)) {
        t->world.position = {0.0f, -0.01f, 0.0f};
        t->world.scale = {level.groundSize.x, 0.02f, level.groundSize.y};
    }
    world.addComponent<MeshComponent>(groundVis, MeshComponent{
        .meshPath = "assets/stone_siege/meshes/environment/ground_plane.gltf",
        .materialPath = "assets/stone_siege/materials/gravel_pbr.json",
    });

    int totalBlocks = 0;
    for (const auto& block : level.structures) {
        spawnBlock(world, physics, block.position, block.size, parseMaterial(block.material),
                   block.rotationY * 3.14159265f / 180.0f);
        ++totalBlocks;
    }
    for (const auto& stack : level.stacks) {
        spawnStack(world, physics, stack);
        if (stack.pattern == "pyramid_3x3") totalBlocks += 6;
        else if (stack.pattern == "pyramid_4x4") totalBlocks += 10;
        else if (stack.pattern == "tower_6") totalBlocks += 6;
    }

    int totalTargets = static_cast<int>(level.targets.size());
    for (const auto& target : level.targets) {
        spawnTarget(world, physics, target);
    }

    out.player = world.create();
    world.addComponent<PlayerTag>(out.player);
    world.addComponent<TransformComponent>(out.player);
    world.addComponent<CharacterControllerComponent>(out.player);
    world.addComponent<StoneInventoryComponent>(out.player, StoneInventoryComponent{
        .remaining = level.stonesAllowed,
        .selectedType = static_cast<int>(StoneType::Boulder),
        .maxStones = level.stonesAllowed,
    });
    world.addComponent<StoneHudComponent>(out.player, StoneHudComponent{
        .stonesRemaining = level.stonesAllowed,
        .selectedStone = static_cast<int>(StoneType::Boulder),
        .levelName = level.name,
        .objectiveText = level.objectiveType == "destroy_percent"
            ? "Destruir " + std::to_string(static_cast<int>(level.objectiveTarget)) + "% dos blocos"
            : "Eliminar todos os alvos",
    });

    out.playerBody = physics.createCapsuleBody({
        .position = level.spawnPosition,
        .halfExtents = {0.35f, 0.9f, 0.35f},
        .mass = 75.0f,
        .dynamic = true,
        .layer = CollisionLayer::Player,
    });

    if (auto* pt = world.getComponent<TransformComponent>(out.player)) {
        pt->world.position = level.spawnPosition;
    }
    camera.position = level.spawnPosition + Vec3(0.0f, 0.75f, 0.0f);
    camera.yaw = level.spawnYaw * 3.14159265f / 180.0f;
    camera.pitch = -0.05f;

    out.scoreEntity = world.create();
    world.addComponent<StoneScoreComponent>(out.scoreEntity, StoneScoreComponent{
        .totalBlocks = totalBlocks,
        .totalTargets = totalTargets,
        .objectiveTarget = level.objectiveTarget,
        .objectiveType = level.objectiveType,
    });

    engine::core::Log::info("Stone Siege level '{}' pronto — {} blocos, {} alvos, {} pedras",
                    level.name, totalBlocks, totalTargets, level.stonesAllowed);
}

} // namespace game::stone_siege
