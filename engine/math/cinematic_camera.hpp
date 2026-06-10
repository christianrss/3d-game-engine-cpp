#pragma once

#include "engine/math/camera.hpp"
#include "engine/math/types.hpp"

namespace engine::math {

enum class CinematicMode {
    FPS,
    LaunchFollow,
    ImpactReplay,
    VictoryPan,
};

/// Câmera cinematográfica com slow-mo e transições suaves.
class CinematicCamera {
public:
    void setMode(CinematicMode mode);
    [[nodiscard]] CinematicMode mode() const { return m_mode; }

    void beginLaunchFollow(const Vec3& stonePos);
    void beginImpactReplay(const Vec3& impactPoint);
    void beginVictoryPan(const Vec3& focusPoint);
    void skip();

    void update(float dt, const Camera& playerCamera, const Vec3& followTarget);
    void applyTo(Camera& outCamera) const;

    [[nodiscard]] bool isActive() const { return m_mode != CinematicMode::FPS; }
    [[nodiscard]] float desiredTimeScale() const { return m_timeScale; }

private:
    CinematicMode m_mode = CinematicMode::FPS;
    CinematicMode m_targetMode = CinematicMode::FPS;
    Vec3 m_focusPoint{};
    Vec3 m_orbitCenter{};
    float m_timer = 0.0f;
    float m_duration = 0.0f;
    float m_timeScale = 1.0f;
    float m_orbitAngle = 0.0f;
    float m_blend = 0.0f;
    Camera m_blendedCamera{};
    bool m_skipped = false;
};

} // namespace engine::math
