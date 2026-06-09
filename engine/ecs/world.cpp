#include "world.hpp"

#include <algorithm>

namespace engine::ecs {

Entity World::create() {
    Entity entity;
    if (!m_freeIds.empty()) {
        entity.id = m_freeIds.front();
        m_freeIds.pop();
        entity.generation = m_generations[entity.id];
    } else {
        entity.id = m_nextId++;
        if (m_generations.size() <= entity.id) {
            m_generations.resize(entity.id + 1, 0);
        }
        entity.generation = m_generations[entity.id];
    }
    m_alive.push_back(entity);
    return entity;
}

void World::destroy(Entity entity) {
    m_generations[entity.id]++;
    m_freeIds.push(entity.id);
    m_alive.erase(
        std::remove_if(m_alive.begin(), m_alive.end(),
                       [&](const Entity& e) { return e.id == entity.id && e.generation == entity.generation; }),
        m_alive.end());
}

void World::addSystem(std::unique_ptr<ISystem> system) {
    m_systems.push_back(std::move(system));
}

void World::update(float dt) {
    for (auto& system : m_systems) {
        system->update(*this, dt);
    }
}

} // namespace engine::ecs
