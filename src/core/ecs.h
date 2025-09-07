#pragma once

#include <unordered_map>
#include <vector>
#include <memory>
#include <typeindex>
#include <type_traits>
#include <cstdint>
#include <queue>
#include <bitset>
#include <array>

namespace RocketLander {

using EntityID = std::uint32_t;
constexpr EntityID INVALID_ENTITY = 0;

// Base component class for type safety
struct Component {
    virtual ~Component() = default;
};

// Component storage interface
class ComponentArrayBase {
public:
    virtual ~ComponentArrayBase() = default;
    virtual void entityDestroyed(EntityID entity) = 0;
};

// Typed component storage
template<typename T>
class ComponentArray : public ComponentArrayBase {
    static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");
    
public:
    void addComponent(EntityID entity, T component) {
        if (m_entityToIndex.find(entity) != m_entityToIndex.end()) {
            return; // Component already exists
        }
        
        size_t newIndex = m_size;
        m_entityToIndex[entity] = newIndex;
        m_indexToEntity[newIndex] = entity;
        m_componentArray[newIndex] = component;
        ++m_size;
    }
    
    void removeComponent(EntityID entity) {
        if (m_entityToIndex.find(entity) == m_entityToIndex.end()) {
            return; // Component doesn't exist
        }
        
        // Move last element to deleted element's place to maintain density
        size_t indexOfRemovedEntity = m_entityToIndex[entity];
        size_t indexOfLastElement = m_size - 1;
        m_componentArray[indexOfRemovedEntity] = m_componentArray[indexOfLastElement];
        
        // Update map to point to moved spot
        EntityID entityOfLastElement = m_indexToEntity[indexOfLastElement];
        m_entityToIndex[entityOfLastElement] = indexOfRemovedEntity;
        m_indexToEntity[indexOfRemovedEntity] = entityOfLastElement;
        
        m_entityToIndex.erase(entity);
        m_indexToEntity.erase(indexOfLastElement);
        --m_size;
    }
    
    T& getComponent(EntityID entity) {
        return m_componentArray[m_entityToIndex[entity]];
    }
    
    bool hasComponent(EntityID entity) const {
        return m_entityToIndex.find(entity) != m_entityToIndex.end();
    }
    
    void entityDestroyed(EntityID entity) override {
        if (m_entityToIndex.find(entity) != m_entityToIndex.end()) {
            removeComponent(entity);
        }
    }
    
private:
    std::array<T, 5000> m_componentArray{};
    std::unordered_map<EntityID, size_t> m_entityToIndex{};
    std::unordered_map<size_t, EntityID> m_indexToEntity{};
    size_t m_size{};
};

// Entity-Component-System manager
class ECS {
public:
    ECS();
    ~ECS() = default;
    
    // Entity management
    EntityID createEntity();
    void destroyEntity(EntityID entity);
    
    // Component management
    template<typename T>
    void registerComponent() {
        static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");
        
        const char* typeName = typeid(T).name();
        if (m_componentTypes.find(typeName) != m_componentTypes.end()) {
            return; // Already registered
        }
        
        m_componentTypes[typeName] = m_nextComponentType;
        m_componentArrays[typeName] = std::make_shared<ComponentArray<T>>();
        ++m_nextComponentType;
    }
    
    template<typename T>
    void addComponent(EntityID entity, T component) {
        getComponentArray<T>()->addComponent(entity, component);
        
        auto& signature = m_signatures[entity];
        signature.set(getComponentType<T>(), true);
    }
    
    template<typename T>
    void removeComponent(EntityID entity) {
        getComponentArray<T>()->removeComponent(entity);
        
        auto& signature = m_signatures[entity];
        signature.set(getComponentType<T>(), false);
    }
    
    template<typename T>
    T& getComponent(EntityID entity) {
        return getComponentArray<T>()->getComponent(entity);
    }
    
    template<typename T>
    bool hasComponent(EntityID entity) const {
        return const_cast<ECS*>(this)->getComponentArray<T>()->hasComponent(entity);
    }
    
    template<typename T>
    uint8_t getComponentType() {
        const char* typeName = typeid(T).name();
        return m_componentTypes[typeName];
    }
    
private:
    std::queue<EntityID> m_availableEntities{};
    std::array<std::bitset<32>, 5000> m_signatures{};
    std::unordered_map<const char*, uint8_t> m_componentTypes{};
    std::unordered_map<const char*, std::shared_ptr<ComponentArrayBase>> m_componentArrays{};
    uint32_t m_livingEntityCount{};
    uint8_t m_nextComponentType{};
    
    template<typename T>
    std::shared_ptr<ComponentArray<T>> getComponentArray() {
        const char* typeName = typeid(T).name();
        return std::static_pointer_cast<ComponentArray<T>>(m_componentArrays[typeName]);
    }
};

} // namespace RocketLander