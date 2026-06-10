#include "cinematic_camera.hpp"

#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>

namespace engine::math {

namespace {

float easeInOut(float t) {
    return t < 0.5f ? 2.0f * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) / 2.0f;
}

} // namespace

void CinematicCamera::setMode(CinematicMode mode) {
    m_mode = mode;
    m_targetMode = mode;
    if (mode == CinematicMode::FPS) {
        m_timeScale = 1.0f;
        m_timer = 0.0f;
        m_skipped = false;
    }
}

void CinematicCamera::beginLaunchFollow(const Vec3& stonePos) {
    m_mode = CinematicMode::LaunchFollow;
    m_focusPoint = stonePos;
    m_timer = 0.0f;
    m_duration = 1.2f;
    m_timeScale = 1.0f;
    m_skipped = false;
}

void CinematicCamera::beginImpactReplay(const Vec3& impactPoint) {
    m_mode = CinematicMode::ImpactReplay;
    m_orbitCenter = impactPoint;
    m_timer = 0.0f;
    m_duration = 2.0f;
    m_timeScale = 0.25f;
    m_orbitAngle = 0.0f;
    m_skipped = false;
}

void CinematicCamera::beginVictoryPan(const Vec3& focusPoint) {
    m_mode = CinematicMode::VictoryPan;
    m_orbitCenter = focusPoint;
    m_timer = 0.0f;
    m_duration = 3.0f;
    m_timeScale = 0.5f;
    m_orbitAngle = 0.0f;
    m_skipped = false;
}

void CinematicCamera::skip() {
    m_skipped = true;
    setMode(CinematicMode::FPS);
}

void CinematicCamera::update(float dt, const Camera& playerCamera, const Vec3& followTarget) {
    if (m_mode == CinematicMode::FPS) {
        m_blendedCamera = playerCamera;
        return;
    }

    m_timer += dt;
    const float t = std::min(1.0f, m_timer / m_duration);

    if (m_mode == CinematicMode::LaunchFollow) {
        m_focusPoint = followTarget;
        m_blendedCamera = playerCamera;
        const Vec3 offset = playerCamera.right() * 1.5f + playerCamera.up() * 0.8f - playerCamera.forward() * 2.0f;
        m_blendedCamera.position = followTarget + offset;
        m_blendedCamera.lookAt(followTarget);
        if (t >= 1.0f) setMode(CinematicMode::FPS);
        return;
    }

    if (m_mode == CinematicMode::ImpactReplay || m_mode == CinematicMode::VictoryPan) {
        m_orbitAngle += dt * (m_mode == CinematicMode::ImpactReplay ? 1.2f : 0.5f);
        const float radius = m_mode == CinematicMode::ImpactReplay ? 6.0f : 12.0f;
        const float height = m_mode == CinematicMode::ImpactReplay ? 3.0f : 8.0f;
        m_blendedCamera.position = m_orbitCenter + Vec3(std::sin(m_orbitAngle) * radius, height,
                                                        std::cos(m_orbitAngle) * radius);
        m_blendedCamera.lookAt(m_orbitCenter + Vec3(0.0f, 1.0f, 0.0f));
        if (t >= 1.0f) setMode(CinematicMode::FPS);
        (void)easeInOut(t);
        return;
    }
}

void CinematicCamera::applyTo(Camera& outCamera) const {
    if (m_mode == CinematicMode::FPS) return;
    outCamera = m_blendedCamera;
}

} // namespace engine::math
