#include "game_state.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <format>

namespace RocketLander {

GameState::GameState() {
}

GameState::~GameState() {
    shutdown();
}

void GameState::initialize(ECS& ecs, PhysicsSystem& physics) {
    std::cout << "Initializing game state..." << std::endl;
    
    // Set default planet (Earth)
    setPlanet(PlanetType::Earth);
    
    // Create player company
    createPlayerCompany(ecs);
    
    // Create planet environment
    createPlanetEnvironment(ecs);
    
    // Create test rocket
    createTestRocket(ecs, physics);
    
    m_initialized = true;
    std::cout << "Game state initialized" << std::endl;
}

void GameState::update(float deltaTime, ECS& ecs, PhysicsSystem& physics) {
    if (!m_initialized) return;
    
    // Update rocket controls
    updateRocketControls(deltaTime, ecs);
    
    // TODO: Update game logic, check landing conditions, etc.
}

void GameState::shutdown() {
    if (m_initialized) {
        m_playerRocket = INVALID_ENTITY;
        m_planetEntity = INVALID_ENTITY;
        m_initialized = false;
        std::cout << "Game state shutdown" << std::endl;
    }
}

void GameState::setPlanet(PlanetType planet) {
    m_currentPlanet = planet;
    PlanetProperties props = getPlanetProperties(planet);
    
    std::cout << std::format("Setting planet to {}: gravity={:.2f} m/s², atmosphere density={:.3f} kg/m³",
                            props.name, props.gravity, props.atmosphereDensity) << std::endl;
}

EntityID GameState::createRocket(const Math::Vec2& position) {
    // This will be implemented when we have proper entity creation
    return INVALID_ENTITY;
}

void GameState::destroyRocket(EntityID rocket) {
    // TODO: Implement rocket destruction
}

void GameState::handleKeyInput(int key, int action) {
    bool pressed = (action == GLFW_PRESS || action == GLFW_REPEAT);
    
    switch (key) {
        case GLFW_KEY_W:
        case GLFW_KEY_UP:
            m_input.mainEngine = pressed;
            break;
        case GLFW_KEY_S:
        case GLFW_KEY_DOWN:
            m_input.thrustDown = pressed;
            break;
        case GLFW_KEY_A:
        case GLFW_KEY_LEFT:
            m_input.rotateLeft = pressed;
            break;
        case GLFW_KEY_D:
        case GLFW_KEY_RIGHT:
            m_input.rotateRight = pressed;
            break;
        case GLFW_KEY_I:
            m_input.rcsN = pressed;
            break;
        case GLFW_KEY_K:
            m_input.rcsS = pressed;
            break;
        case GLFW_KEY_J:
            m_input.rcsW = pressed;
            break;
        case GLFW_KEY_L:
            m_input.rcsE = pressed;
            break;
        case GLFW_KEY_SPACE:
            if (action == GLFW_PRESS) {
                // Toggle main engine
                m_input.mainEngine = !m_input.mainEngine;
                std::cout << "Main engine " << (m_input.mainEngine ? "ON" : "OFF") << std::endl;
            }
            break;
    }
}

void GameState::updateRocketControls(float deltaTime, ECS& ecs) {
    if (m_playerRocket == INVALID_ENTITY) return;
    
    // TODO: Apply control inputs to rocket component
    // This would update the RocketComponent's thrust settings
    // based on the current input state
    
    // For now, just print debug info when controls are active
    static bool lastEngineState = false;
    if (m_input.mainEngine != lastEngineState) {
        std::cout << std::format("Rocket controls - Main engine: {}", m_input.mainEngine ? "ON" : "OFF") << std::endl;
        lastEngineState = m_input.mainEngine;
    }
}

void GameState::createTestRocket(ECS& ecs, PhysicsSystem& physics) {
    // Create a test rocket entity
    EntityID rocket = ecs.createEntity();
    if (rocket == INVALID_ENTITY) {
        std::cout << "Failed to create rocket entity" << std::endl;
        return;
    }
    
    // Add transform component (starting position above ground)
    Transform transform;
    transform.position = {0.0f, 100.0f};  // 100m above ground
    transform.rotation = 0.0f;
    transform.scale = {3.66f, 47.0f};     // Falcon 9 approximate dimensions (m)
    ecs.addComponent(rocket, transform);
    
    // Add rigid body
    RigidBody rigidBody;
    rigidBody.density = 1.0f;
    rigidBody.friction = 0.3f;
    rigidBody.restitution = 0.1f;
    rigidBody.isStatic = false;
    ecs.addComponent(rocket, rigidBody);
    
    // Add rocket component with realistic Falcon 9-like properties
    RocketComponent rocketComp;
    // Values already set with defaults in the struct
    ecs.addComponent(rocket, rocketComp);
    
    // Add aerodynamics
    Aerodynamics aero;
    // Values already set with defaults
    ecs.addComponent(rocket, aero);
    
    // Create physics body
    physics.createRigidBody(rocket, transform, rigidBody);
    
    m_playerRocket = rocket;
    
    std::cout << std::format("Created test rocket entity {} at position ({:.1f}, {:.1f})",
                            rocket, transform.position.x, transform.position.y) << std::endl;
}

void GameState::createPlanetEnvironment(ECS& ecs) {
    // Create planet entity with atmosphere
    EntityID planet = ecs.createEntity();
    if (planet == INVALID_ENTITY) {
        std::cout << "Failed to create planet entity" << std::endl;
        return;
    }
    
    // Add atmosphere component
    Atmosphere atmosphere;
    PlanetProperties props = getPlanetProperties(m_currentPlanet);
    atmosphere.density = props.atmosphereDensity;
    ecs.addComponent(planet, atmosphere);
    
    m_planetEntity = planet;
    
    std::cout << std::format("Created planet environment for {}", props.name) << std::endl;
}

PlanetProperties GameState::getPlanetProperties(PlanetType planet) const {
    switch (planet) {
        case PlanetType::Earth:
            return {Math::EARTH_GRAVITY, Math::EARTH_ATMOSPHERE, "Earth"};
        case PlanetType::Moon:
            return {Math::MOON_GRAVITY, 0.0f, "Moon"};
        case PlanetType::Mars:
            return {Math::MARS_GRAVITY, Math::MARS_ATMOSPHERE, "Mars"};
        case PlanetType::Europa:
            return {Math::EUROPA_GRAVITY, 0.0f, "Europa"};
        case PlanetType::Titan:
            return {Math::TITAN_GRAVITY, Math::TITAN_ATMOSPHERE, "Titan"};
        default:
            return {Math::EARTH_GRAVITY, Math::EARTH_ATMOSPHERE, "Unknown"};
    }
}

void GameState::createPlayerCompany(ECS& ecs) {
    // Create player company entity
    EntityID company = ecs.createEntity();
    if (company == INVALID_ENTITY) {
        std::cout << "Failed to create player company entity" << std::endl;
        return;
    }
    
    // Add company finances component
    CompanyFinances finances;
    finances.cashBalance = 1000000;  // Starting with 1M credits
    finances.reputation = 100;       // Starting reputation
    finances.totalMissions = 0;
    finances.successfulMissions = 0;
    finances.failedMissions = 0;
    ecs.addComponent(company, finances);
    
    // Add research data component
    ResearchData research;
    // All research levels start at 1 (basic level)
    ecs.addComponent(company, research);
    
    m_playerCompany = company;
    
    std::cout << std::format("Created player company entity {} with {} credits and {} reputation",
                            company, finances.cashBalance, finances.reputation) << std::endl;
}

} // namespace RocketLander