#pragma once

#include "engine/math/camera.hpp"
#include "engine/math/orbital.hpp"
#include "engine/math/transform.hpp"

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
    bool dynamic = true;
    float mass = 1.0f;
    math::Vec3 velocity{0.0f};
};

struct CharacterControllerComponent {
    float walkSpeed = 3.0f;
    float sprintSpeed = 5.0f;
    float jumpSpeed = 4.0f;
    bool onGround = false;
};

struct VehicleComponent {
    float thrust = 0.0f;
    float maxThrust = 50000.0f;
    float fuel = 100.0f;
    float torque = 0.0f;
    bool occupied = false;
};

struct WeaponComponent {
    float fireRate = 10.0f;
    float cooldown = 0.0f;
    int ammo = 30;
    int magazineSize = 30;
    float spread = 0.02f;
    float recoil = 0.5f;
};

struct ProjectileComponent {
    float speed = 200.0f;
    float lifetime = 3.0f;
    float damage = 25.0f;
    math::Vec3 direction{0.0f, 0.0f, 1.0f};
};

struct ViewModelComponent {
    std::string meshPath;
    std::string animationIdle;
    std::string animationFire;
    std::string animationReload;
    std::string currentAnimation;
    float animationTime = 0.0f;
};

struct PlayerTag {};
struct EnemyTag {};

struct HudStateComponent {
    float health = 100.0f;
    float oxygen = 100.0f;
    float altitude = 0.0f;
    math::Vec2 minimapPosition{0.0f};
};

} // namespace engine::ecs
