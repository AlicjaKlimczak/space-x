#pragma once

#if HAS_BOX2D
#include <box2d/box2d.h>
#else
#include "physics_stub.h"
#endif

#include <memory>
#include <unordered_map>
#include "../core/ecs.h"
#include "../core/math.h"

namespace RocketLander {

struct Transform : public Component {
    Math::Vec2 position{0.0f, 0.0f};
    float rotation{0.0f};        // In radians
    Math::Vec2 scale{1.0f, 1.0f};
};

struct RigidBody : public Component {
    b2Body* body{nullptr};
    float density{1.0f};
    float friction{0.3f};
    float restitution{0.0f};     // Bounciness
    bool isStatic{false};
    bool isSensor{false};
};

struct RocketComponent : public Component {
    float maxThrust{45000.0f};           // Newtons (Falcon 9 single engine)
    float currentThrust{0.0f};           // 0.0 to 1.0 multiplier
    float fuelMass{395700.0f};           // kg (Falcon 9 first stage)
    float dryMass{25600.0f};             // kg (Falcon 9 first stage empty)
    float currentFuelMass{395700.0f};
    float specificImpulse{282.0f};       // seconds (sea level)
    float thrustAngle{0.0f};             // Engine gimbal angle in radians
    float maxGimbalAngle{0.0873f};       // ~5 degrees in radians
    
    // Engine configuration
    bool mainEngineActive{false};
    std::array<bool, 4> rcsThrusters{false, false, false, false};  // N, E, S, W
    float rcsThrust{800.0f};             // Newtons per thruster
    
    // Fuel consumption rate (kg/s at full throttle)
    float fuelConsumptionRate{284.0f};   // Calculated from thrust and Isp
    
    float getTotalMass() const {
        return dryMass + currentFuelMass;
    }
    
    bool hasFuel() const {
        return currentFuelMass > 0.0f;
    }
};

struct Atmosphere : public Component {
    float density{1.225f};               // kg/m³ (Earth sea level)
    float temperature{288.15f};          // K (15°C)
    float pressure{101325.0f};           // Pa (1 atm)
    Math::Vec2 windVelocity{0.0f, 0.0f}; // m/s
};

struct Aerodynamics : public Component {
    float dragCoefficient{0.5f};         // Typical rocket Cd
    float crossSectionalArea{10.5f};     // m² (approximate for Falcon 9)
    float liftCoefficient{0.0f};         // Usually negligible for rockets
};

// Physics world wrapper
class PhysicsWorld {
public:
    PhysicsWorld(const Math::Vec2& gravity = {0.0f, -9.81f});
    ~PhysicsWorld();
    
    void step(float deltaTime);
    void setGravity(const Math::Vec2& gravity);
    
    b2Body* createBody(const b2BodyDef& bodyDef);
    void destroyBody(b2Body* body);
    
    b2World* getWorld() { return m_world.get(); }
    
private:
    std::unique_ptr<b2World> m_world;
};

// Main physics system
class PhysicsSystem {
public:
    PhysicsSystem();
    ~PhysicsSystem();
    
    void initialize();
    void update(float deltaTime, ECS& ecs);
    void shutdown();
    
    void setPlanetProperties(float gravity, float atmosphereDensity);
    Math::Vec2 getGravity() const;
    
    // Entity physics management
    void createRigidBody(EntityID entity, const Transform& transform, const RigidBody& rigidBody);
    void updateTransformFromPhysics(EntityID entity, Transform& transform, const RigidBody& rigidBody);
    void updatePhysicsFromTransform(EntityID entity, const Transform& transform, RigidBody& rigidBody);
    
    PhysicsWorld& getWorld() { return *m_world; }
    
    // Physics constants
    static constexpr float TIME_STEP = 1.0f / 60.0f;  // 60 Hz physics
    static constexpr int VELOCITY_ITERATIONS = 6;
    static constexpr int POSITION_ITERATIONS = 2;

private:
    void updateRocketPhysics(EntityID entity, RocketComponent& rocket, RigidBody& rigidBody, 
                            const Atmosphere& atmosphere, const Aerodynamics& aero, float deltaTime);
    void applyRocketThrust(b2Body* body, const RocketComponent& rocket);
    void applyAtmosphericDrag(b2Body* body, const Atmosphere& atmosphere, 
                             const Aerodynamics& aero, const Math::Vec2& velocity);
    void updateFuelConsumption(RocketComponent& rocket, float deltaTime);
    
    Math::Vec2 calculateThrustVector(const RocketComponent& rocket) const;
    
    std::unique_ptr<PhysicsWorld> m_world;
    std::unordered_map<EntityID, b2Body*> m_entityToBody;
};

} // namespace RocketLander