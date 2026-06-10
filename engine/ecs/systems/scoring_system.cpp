#include "scoring_system.hpp"

#include "engine/ecs/components.hpp"

namespace engine::ecs::systems {

namespace {

bool hasActiveStoneInFlight(World& world) {
    for (const EntityId id : world.components<ThrowableStoneComponent>().entities()) {
        if (const auto* s = world.components<ThrowableStoneComponent>().get(id)) {
            if (s->active) return true;
        }
    }
    return false;
}

} // namespace

ScoringSystem::ScoringSystem(Entity playerEntity) : m_playerEntity(playerEntity) {}

int ScoringSystem::computeStars(int score, int maxScore) const {
    if (maxScore <= 0) return 1;
    const float ratio = static_cast<float>(score) / static_cast<float>(maxScore);
    if (ratio >= 0.85f) return 3;
    if (ratio >= 0.55f) return 2;
    if (ratio >= 0.25f) return 1;
    return 0;
}

void ScoringSystem::evaluateLevel(World& world) {
    StoneScoreComponent* score = nullptr;
    for (const EntityId id : world.components<StoneScoreComponent>().entities()) {
        score = world.components<StoneScoreComponent>().get(id);
        if (score) break;
    }
    if (!score || score->levelComplete || score->levelFailed) return;

    const auto* inv = world.getComponent<StoneInventoryComponent>(m_playerEntity);
    const int stonesLeft = inv ? inv->remaining : 0;

    float destroyPercent = 0.0f;
    if (score->totalBlocks > 0) {
        destroyPercent = 100.0f * static_cast<float>(score->blocksDestroyed) / static_cast<float>(score->totalBlocks);
    }

    bool objectiveMet = false;
    if (score->objectiveType == "destroy_percent") {
        objectiveMet = destroyPercent >= score->objectiveTarget;
    } else if (score->objectiveType == "destroy_all_targets") {
        objectiveMet = score->targetsDestroyed >= score->totalTargets;
    } else if (score->objectiveType == "combo") {
        objectiveMet = destroyPercent >= score->objectiveTarget &&
                         score->targetsDestroyed >= score->totalTargets;
    }

    if (objectiveMet) {
        score->levelComplete = true;
        score->score += stonesLeft * 200;
        const int maxScore = score->totalBlocks * 250 + score->totalTargets * 500 + 8 * 200;
        score->stars = computeStars(score->score, maxScore);
        if (auto* hud = world.getComponent<StoneHudComponent>(m_playerEntity)) {
            hud->stars = score->stars;
            hud->score = score->score;
        }
        m_evaluated = true;
        return;
    }

    if (stonesLeft <= 0 && !hasActiveStoneInFlight(world)) {
        score->levelFailed = true;
        m_evaluated = true;
    }
}

void ScoringSystem::update(World& world, float dt) {
    (void)dt;
    if (m_evaluated) return;

    StoneScoreComponent* score = nullptr;
    for (const EntityId id : world.components<StoneScoreComponent>().entities()) {
        score = world.components<StoneScoreComponent>().get(id);
        if (score) {
            m_scoreEntity = Entity{id};
            break;
        }
    }
    if (!score) return;

    if (auto* hud = world.getComponent<StoneHudComponent>(m_playerEntity)) {
        hud->score = score->score;
    }

    evaluateLevel(world);
}

} // namespace engine::ecs::systems
