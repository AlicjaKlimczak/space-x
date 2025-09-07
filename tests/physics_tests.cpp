#include <gtest/gtest.h>
#include "../src/physics/physics_system.h"
#include "../src/core/math.h"

using namespace RocketLander;

class PhysicsTest : public ::testing::Test {
protected:
    void SetUp() override {
        physics.initialize();
    }
    
    void TearDown() override {
        physics.shutdown();
    }
    
    PhysicsSystem physics;
    ECS ecs;
};

TEST_F(PhysicsTest, GravityInitialization) {
    Math::Vec2 gravity = physics.getGravity();
    EXPECT_FLOAT_EQ(gravity.x, 0.0f);
    EXPECT_FLOAT_EQ(gravity.y, -9.81f);  // Default Earth gravity
}

TEST_F(PhysicsTest, PlanetProperties) {
    physics.setPlanetProperties(Math::MARS_GRAVITY, Math::MARS_ATMOSPHERE);
    Math::Vec2 gravity = physics.getGravity();
    EXPECT_FLOAT_EQ(gravity.y, -Math::MARS_GRAVITY);
}

TEST_F(PhysicsTest, RocketComponent) {
    RocketComponent rocket;
    
    EXPECT_GT(rocket.maxThrust, 0.0f);
    EXPECT_GT(rocket.fuelMass, 0.0f);
    EXPECT_TRUE(rocket.hasFuel());
    EXPECT_GT(rocket.getTotalMass(), rocket.dryMass);
}

TEST_F(PhysicsTest, AtmosphericDrag) {
    float drag = Math::calculateAtmosphericDrag(100.0f, 1.225f, 0.5f, 10.0f);
    EXPECT_GT(drag, 0.0f);
    
    // At higher velocity, drag should be much higher (quadratic relationship)
    float drag2 = Math::calculateAtmosphericDrag(200.0f, 1.225f, 0.5f, 10.0f);
    EXPECT_GT(drag2, drag * 3.0f);  // Should be ~4x but allowing some margin
}