#pragma once

#include "component_storage.hpp"

#include <queue>
#include <vector>

namespace engine::ecs {

class World;

class ISystem {
public:
    virtual ~ISystem() = default;
    virtual void update(World& world, float dt) = 0;
};

class World {
public:
    Entity create();
    void destroy(Entity entity);

    template<typename T>
    ComponentArray<T>& registerComponent() {
        return m_registry.registerComponent<T>();
    }

    template<typename T>
    ComponentArray<T>& components() {
        return m_registry.get<T>();
    }

    template<typename T>
    const ComponentArray<T>& components() const {
        return const_cast<World*>(this)->m_registry.get<T>();
    }

    template<typename T, typename... Args>
    T& addComponent(Entity entity, Args&&... args) {
        return m_registry.get<T>().emplace(entity.id, T{std::forward<Args>(args)...});
    }

    template<typename T>
    T* getComponent(Entity entity) {
        return m_registry.get<T>().get(entity.id);
    }

    template<typename T>
    const T* getComponent(Entity entity) const {
        return const_cast<World*>(this)->m_registry.get<T>().get(entity.id);
    }

    template<typename T>
    void removeComponent(Entity entity) {
        m_registry.remove<T>(entity.id);
    }

    void addSystem(std::unique_ptr<ISystem> system);
    void update(float dt);

    [[nodiscard]] const std::vector<Entity>& entities() const { return m_alive; }

private:
    ComponentRegistry m_registry;
    std::vector<Entity> m_alive;
    std::vector<std::unique_ptr<ISystem>> m_systems;
    std::queue<EntityId> m_freeIds;
    std::vector<uint32_t> m_generations;
    EntityId m_nextId = 1;
};

} // namespace engine::ecs
