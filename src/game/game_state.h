#pragma once

#include "../core/ecs.h"
#include "../physics/physics_system.h"
#include "../economics/company.h"
#include "../core/math.h"
#include <memory>

namespace RocketLander {

enum class PlanetType {
    Earth,
    Moon,
    Mars,
    Europa,
    Titan
};

struct PlanetProperties {
    float gravity;
    float atmosphereDensity;
    std::string name;
};

class GameState {
public:
    GameState();
    ~GameState();
    
    void initialize(ECS& ecs, PhysicsSystem& physics);
    void update(float deltaTime, ECS& ecs, PhysicsSystem& physics);
    void shutdown();
    
    // Game world management
    void setPlanet(PlanetType planet);
    EntityID createRocket(const Math::Vec2& position);
    void destroyRocket(EntityID rocket);
    
    // Input handling
    void handleKeyInput(int key, int action);
    void updateRocketControls(float deltaTime, ECS& ecs);
    
    EntityID getPlayerRocket() const { return m_playerRocket; }
    PlanetType getCurrentPlanet() const { return m_currentPlanet; }
    
private:
    void createPlayerCompany(ECS& ecs);
    void createTestRocket(ECS& ecs, PhysicsSystem& physics);
    void createPlanetEnvironment(ECS& ecs);
    
    PlanetProperties getPlanetProperties(PlanetType planet) const;
    
    EntityID m_playerRocket{INVALID_ENTITY};
    EntityID m_playerCompany{INVALID_ENTITY};
    EntityID m_planetEntity{INVALID_ENTITY};
    PlanetType m_currentPlanet{PlanetType::Earth};
    
    // Input state
    struct InputState {
        bool thrustUp{false};
        bool thrustDown{false};
        bool rotateLeft{false};
        bool rotateRight{false};
        bool mainEngine{false};
        bool rcsN{false}, rcsE{false}, rcsS{false}, rcsW{false};
    } m_input;
    
    bool m_initialized{false};
};

} // namespace RocketLander