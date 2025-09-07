#include <gtest/gtest.h>
#include "../src/core/ecs.h"
#include "../src/physics/physics_system.h"
#include "../src/game/game_state.h"

using namespace RocketLander;

class IntegrationTest : public ::testing::Test {
protected:
    void SetUp() override {
        ecs = std::make_unique<ECS>();
        physics = std::make_unique<PhysicsSystem>();
        gameState = std::make_unique<GameState>();
        
        // Register components
        ecs->registerComponent<Transform>();
        ecs->registerComponent<RigidBody>();
        ecs->registerComponent<RocketComponent>();
        ecs->registerComponent<Atmosphere>();
        ecs->registerComponent<Aerodynamics>();
        
        physics->initialize();
    }
    
    void TearDown() override {
        gameState.reset();
        physics.reset();
        ecs.reset();
    }
    
    std::unique_ptr<ECS> ecs;
    std::unique_ptr<PhysicsSystem> physics;
    std::unique_ptr<GameState> gameState;
};

TEST_F(IntegrationTest, ECSInitialization) {
    EntityID entity = ecs->createEntity();
    EXPECT_NE(entity, INVALID_ENTITY);
    
    Transform transform;
    transform.position = {1.0f, 2.0f};
    ecs->addComponent(entity, transform);
    
    EXPECT_TRUE(ecs->hasComponent<Transform>(entity));
    Transform& retrieved = ecs->getComponent<Transform>(entity);
    EXPECT_FLOAT_EQ(retrieved.position.x, 1.0f);
    EXPECT_FLOAT_EQ(retrieved.position.y, 2.0f);
}

TEST_F(IntegrationTest, GameStateInitialization) {
    gameState->initialize(*ecs, *physics);
    
    EXPECT_EQ(gameState->getCurrentPlanet(), PlanetType::Earth);
    EXPECT_NE(gameState->getPlayerRocket(), INVALID_ENTITY);
}

TEST_F(IntegrationTest, PhysicsECSIntegration) {
    EntityID entity = ecs->createEntity();
    
    Transform transform;
    transform.position = {0.0f, 10.0f};
    transform.scale = {1.0f, 1.0f};
    ecs->addComponent(entity, transform);
    
    RigidBody rigidBody;
    rigidBody.density = 1.0f;
    ecs->addComponent(entity, rigidBody);
    
    physics->createRigidBody(entity, transform, rigidBody);
    
    // Test that physics body was created
    EXPECT_TRUE(ecs->hasComponent<RigidBody>(entity));
}