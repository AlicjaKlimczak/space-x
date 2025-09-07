#include "ecs.h"
#include <queue>
#include <bitset>

namespace RocketLander {

ECS::ECS() {
    // Initialize the queue with all possible entity IDs
    for (EntityID entity = 1; entity < 5000; ++entity) {
        m_availableEntities.push(entity);
    }
}

EntityID ECS::createEntity() {
    if (m_availableEntities.empty()) {
        return INVALID_ENTITY; // No more entities available
    }
    
    EntityID id = m_availableEntities.front();
    m_availableEntities.pop();
    ++m_livingEntityCount;
    
    return id;
}

void ECS::destroyEntity(EntityID entity) {
    if (entity == INVALID_ENTITY || entity >= 5000) {
        return;
    }
    
    // Clear the entity's signature
    m_signatures[entity].reset();
    
    // Notify all component arrays that entity was destroyed
    for (auto const& pair : m_componentArrays) {
        auto const& component = pair.second;
        component->entityDestroyed(entity);
    }
    
    // Put the entity ID back at the front of the queue
    m_availableEntities.push(entity);
    --m_livingEntityCount;
}

} // namespace RocketLander