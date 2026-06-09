#pragma once

#include "entity.hpp"

#include <cassert>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace engine::ecs {

/// @brief Armazena componentes por tipo em arrays densos (cache-friendly).
class IComponentArray {
public:
    virtual ~IComponentArray() = default;
    virtual void remove(EntityId id) = 0;
    virtual bool has(EntityId id) const = 0;
};

template<typename T>
class ComponentArray final : public IComponentArray {
public:
    T& emplace(EntityId id, T component) {
        if (m_idToIndex.contains(id)) {
            m_data[m_idToIndex[id]] = std::move(component);
            return m_data[m_idToIndex[id]];
        }
        const std::size_t index = m_data.size();
        m_idToIndex[id] = index;
        m_indexToId.push_back(id);
        m_data.push_back(std::move(component));
        return m_data.back();
    }

    T* get(EntityId id) {
        const auto it = m_idToIndex.find(id);
        if (it == m_idToIndex.end()) return nullptr;
        return &m_data[it->second];
    }

    [[nodiscard]] const T* get(EntityId id) const {
        const auto it = m_idToIndex.find(id);
        if (it == m_idToIndex.end()) return nullptr;
        return &m_data[it->second];
    }

    void remove(EntityId id) override {
        const auto it = m_idToIndex.find(id);
        if (it == m_idToIndex.end()) return;

        const std::size_t index = it->second;
        const std::size_t last = m_data.size() - 1;

        m_data[index] = std::move(m_data[last]);
        const EntityId movedId = m_indexToId[last];
        m_idToIndex[movedId] = index;
        m_indexToId[index] = movedId;

        m_data.pop_back();
        m_indexToId.pop_back();
        m_idToIndex.erase(id);
    }

    bool has(EntityId id) const override {
        return m_idToIndex.contains(id);
    }

    [[nodiscard]] const std::vector<T>& data() const { return m_data; }
    [[nodiscard]] const std::vector<EntityId>& entities() const { return m_indexToId; }

private:
    std::vector<T> m_data;
    std::vector<EntityId> m_indexToId;
    std::unordered_map<EntityId, std::size_t> m_idToIndex;
};

class ComponentRegistry {
public:
    template<typename T>
    ComponentArray<T>& registerComponent() {
        const auto type = std::type_index(typeid(T));
        auto array = std::make_unique<ComponentArray<T>>();
        auto* ptr = array.get();
        m_arrays[type] = std::move(array);
        return *ptr;
    }

    template<typename T>
    ComponentArray<T>& get() {
        const auto type = std::type_index(typeid(T));
        auto it = m_arrays.find(type);
        assert(it != m_arrays.end());
        return *static_cast<ComponentArray<T>*>(it->second.get());
    }

    template<typename T>
    void remove(EntityId id) {
        get<T>().remove(id);
    }

private:
    std::unordered_map<std::type_index, std::unique_ptr<IComponentArray>> m_arrays;
};

} // namespace engine::ecs
