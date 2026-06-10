#pragma once

#include "engine/math/camera.hpp"
#include "engine/math/orbital.hpp"
#include "engine/math/transform.hpp"
#include "engine/physics/physics_world.hpp"

#include <string>
#include <vector>

namespace engine::ecs {

struct TransformComponent {
    math::Transform local;
    math::Transform world;
};

struct CameraComponent {
    math::Camera camera;
    bool active = false;
};

struct MeshComponent {
    std::string meshPath;
    std::string materialPath;
};

struct OrbitalBodyComponent {
    math::OrbitalElements elements;
    double elapsedTime = 0.0;
};

struct RigidBodyComponent {
    physics::BodyId bodyId = physics::kInvalidBody;
    bool dynamic = true;
    float mass = 1.0f;
    bool syncFromPhysics = true;
};

enum class StoneType : int {
    Pebble = 0,
    Boulder = 1,
    Granite = 2,
    Split = 3,
    Explosive = 4,
    Count = 5,
};

enum class BlockMaterial : int {
    Wood = 0,
    Stone = 1,
    Glass = 2,
    Concrete = 3,
};

struct StoneInventoryComponent {
    int remaining = 8;
    int selectedType = static_cast<int>(StoneType::Boulder);
    int maxStones = 8;
};

struct ThrowableStoneComponent {
    StoneType stoneType = StoneType::Boulder;
    float mass = 5.0f;
    float damage = 25.0f;
    float breakThreshold = 15.0f;
    float radius = 0.35f;
    physics::BodyId bodyId = physics::kInvalidBody;
    bool active = false;
    float lifetime = 0.0f;
    bool splitOnImpact = false;
    bool explosive = false;
};

struct DestructibleBlockComponent {
    float health = 100.0f;
    float maxHealth = 100.0f;
    BlockMaterial material = BlockMaterial::Stone;
    bool broken = false;
    physics::BodyId bodyId = physics::kInvalidBody;
    physics::ConstraintId constraintId = physics::kInvalidConstraint;
    float breakImpulse = 20.0f;
    int scoreValue = 100;
};

struct StoneTargetComponent {
    float health = 50.0f;
    float maxHealth = 50.0f;
    float scoreValue = 500.0f;
    physics::BodyId bodyId = physics::kInvalidBody;
    bool destroyed = false;
};

struct StoneScoreComponent {
    int score = 0;
    int stars = 0;
    int blocksDestroyed = 0;
    int targetsDestroyed = 0;
    int totalBlocks = 0;
    int totalTargets = 0;
    bool levelComplete = false;
    bool levelFailed = false;
    float objectiveTarget = 70.0f;
    std::string objectiveType = "destroy_percent";
};

struct StoneHudComponent {
    float chargePower = 0.0f;
    bool charging = false;
    int stonesRemaining = 8;
    int selectedStone = 1;
    int score = 0;
    int stars = 0;
    std::string levelName;
    std::string objectiveText;
    float hitMarkerFlash = 0.0f;
    bool cinematicActive = false;
};

struct CharacterControllerComponent {
    float walkSpeed = 3.0f;
    float sprintSpeed = 5.0f;
    float jumpSpeed = 4.0f;
    bool onGround = false;
    float bobPhase = 0.0f;
    float footstepTimer = 0.0f;
    bool isMoving = false;
};

struct VehicleComponent {
    float thrust = 0.0f;
    float maxThrust = 50000.0f;
    float fuel = 100.0f;
    float torque = 0.0f;
    bool occupied = false;
};

struct WeaponComponent {
    float fireRate = 12.0f;
    float cooldown = 0.0f;
    int ammo = 60;
    int magazineSize = 60;
    float spread = 0.004f;
    float recoil = 0.25f;
    bool isLaser = true;
};

struct ProjectileComponent {
    float speed = 900.0f;
    float lifetime = 0.35f;
    float damage = 35.0f;
    math::Vec3 direction{0.0f, 0.0f, 1.0f};
    bool isLaser = true;
    float beamLength = 2.5f;
    bool fromEnemy = false;
    bool visualOnly = false;
};

struct TargetComponent {
    float health = 100.0f;
    float maxHealth = 100.0f;
    float scoreValue = 0.0f;
};

struct DroneComponent {
    math::Vec3 patrolCenter{0.0f};
    float patrolRadius = 10.0f;
    float hoverHeight = 1.6f;
    float orbitPhase = 0.0f;
    float fireCooldown = 0.0f;
    float aggroRange = 42.0f;
    float attackRange = 32.0f;
    float moveSpeed = 3.5f;
    enum class State { Patrol, Chase, Attack };
    State state = State::Patrol;
};

struct ViewModelComponent {
    std::string meshPath;
    std::string animationIdle;
    std::string animationFire;
    std::string animationReload;
    std::string currentAnimation;
    float animationTime = 0.0f;
    float recoilKick = 0.0f;
    float swayRoll = 0.0f;
    float swayPitch = 0.0f;
    math::Vec3 animOffset{0.0f};
    math::Vec3 animRotation{0.0f};
};

struct PlayerTag {};
struct EnemyTag {};

struct GroundVehicleComponent {
    engine::physics::BodyId bodyId = 0;
    float speed = 0.0f;
    float maxSpeed = 22.0f;
    float acceleration = 28.0f;
    float brakeForce = 40.0f;
    float steerSpeed = 2.0f;
    float yaw = 0.0f;
    bool playerControlled = false;
    bool occupied = false;
};

struct TrafficAgentComponent {
    std::vector<math::Vec3> waypoints;
    std::size_t waypointIndex = 0;
    float cruiseSpeed = 11.0f;
};

struct PedestrianAgentComponent {
    std::vector<math::Vec3> waypoints;
    std::size_t waypointIndex = 0;
    float walkSpeed = 1.5f;
    float idleTimer = 0.0f;
};

struct UrbanHudComponent {
    float timeOfDayHours = 8.0f;
    float vehicleSpeed = 0.0f;
    bool inVehicle = false;
    std::string interactHint;
};

struct NpcTag {};

struct HudStateComponent {
    float health = 100.0f;
    float maxHealth = 100.0f;
    float shield = 100.0f;
    float maxShield = 100.0f;
    float shieldRegenDelay = 0.0f;
    float oxygen = 100.0f;
    float altitude = 0.0f;
    float hitMarkerFlash = 0.0f;
    float damageFlash = 0.0f;
    math::Vec2 minimapPosition{0.0f};
};

} // namespace engine::ecs
