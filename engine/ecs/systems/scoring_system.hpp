#pragma once

#include "engine/ecs/entity.hpp"
#include "engine/ecs/world.hpp"

namespace engine::ecs::systems {

/// Tracks score, stars, win/lose conditions.
class ScoringSystem final : public ISystem {
public:
    explicit ScoringSystem(Entity playerEntity);

    void update(World& world, float dt) override;
    [[nodiscard]] int currentLevelIndex() const { return m_levelIndex; }
    void setLevelIndex(int index) { m_levelIndex = index; }

private:
    void evaluateLevel(World& world);
    [[nodiscard]] int computeStars(int score, int maxScore) const;

    Entity m_playerEntity{};
    Entity m_scoreEntity{};
    int m_levelIndex = 0;
    bool m_evaluated = false;
};

} // namespace engine::ecs::systems
