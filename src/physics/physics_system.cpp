#include "physics_system.h"
#include <iostream>
#include <algorithm>
#include <format>

namespace RocketLander {

// PhysicsWorld implementation
PhysicsWorld::PhysicsWorld(const Math::Vec2& gravity) {
    b2Vec2 b2Gravity(gravity.x, gravity.y);
    m_world = std::make_unique<b2World>(b2Gravity);
    
    std::cout << std::format("Physics world created with gravity: ({:.2f}, {:.2f})", gravity.x, gravity.y) << std::endl;
}

PhysicsWorld::~PhysicsWorld() {
    // Box2D world cleanup is handled by unique_ptr
}

void PhysicsWorld::step(float deltaTime) {
    // Use fixed time step for stable physics
    constexpr float fixedTimeStep = 1.0f / 60.0f;
    constexpr int maxSteps = 5;  // Prevent spiral of death
    
    static float accumulator = 0.0f;
    accumulator += deltaTime;
    
    int steps = 0;
    while (accumulator >= fixedTimeStep && steps < maxSteps) {
        m_world->Step(fixedTimeStep, PhysicsSystem::VELOCITY_ITERATIONS, PhysicsSystem::POSITION_ITERATIONS);
        accumulator -= fixedTimeStep;
        ++steps;
    }
}

void PhysicsWorld::setGravity(const Math::Vec2& gravity) {
    m_world->SetGravity(b2Vec2(gravity.x, gravity.y));
}

b2Body* PhysicsWorld::createBody(const b2BodyDef& bodyDef) {
    return m_world->CreateBody(&bodyDef);
}

void PhysicsWorld::destroyBody(b2Body* body) {
    if (body) {
        m_world->DestroyBody(body);
    }
}

// PhysicsSystem implementation
PhysicsSystem::PhysicsSystem() {
}

PhysicsSystem::~PhysicsSystem() {
    shutdown();
}

void PhysicsSystem::initialize() {
    m_world = std::make_unique<PhysicsWorld>();
    std::cout << "Physics system initialized with Box2D" << std::endl;
}

void PhysicsSystem::update(float deltaTime, ECS& ecs) {
    // Update physics world
    m_world->step(deltaTime);
    
    // Process all entities with physics components
    // Note: In a real ECS, we'd iterate over entities with specific component combinations
    // For now, this is a simplified approach
    
    // Update transforms from physics bodies
    // TODO: Implement proper entity iteration when ECS system queries are available
    
    // Update rocket physics (fuel consumption, thrust application, etc.)
    // TODO: Process entities with RocketComponent, RigidBody, Atmosphere, and Aerodynamics
}

void PhysicsSystem::shutdown() {
    if (m_world) {
        // Clean up all physics bodies
        for (auto& [entity, body] : m_entityToBody) {
            m_world->destroyBody(body);
        }
        m_entityToBody.clear();
        
        m_world.reset();
        std::cout << "Physics system shutdown" << std::endl;
    }
}

void PhysicsSystem::setPlanetProperties(float gravity, float atmosphereDensity) {
    if (m_world) {
        m_world->setGravity({0.0f, -gravity});
        std::cout << std::format("Planet properties set: gravity={:.2f} m/s², atmosphere density={:.3f} kg/m³", 
                                gravity, atmosphereDensity) << std::endl;
    }
}

Math::Vec2 PhysicsSystem::getGravity() const {
    if (m_world) {
        b2Vec2 gravity = m_world->getWorld()->GetGravity();
        return {gravity.x, gravity.y};
    }
    return {0.0f, 0.0f};
}

void PhysicsSystem::createRigidBody(EntityID entity, const Transform& transform, const RigidBody& rigidBody) {
    b2BodyDef bodyDef;
    bodyDef.type = rigidBody.isStatic ? b2_staticBody : b2_dynamicBody;
    bodyDef.position.Set(transform.position.x, transform.position.y);
    bodyDef.angle = transform.rotation;
    
    b2Body* body = m_world->createBody(bodyDef);
    
    // Create a simple box fixture for now
    b2PolygonShape shape;
    shape.SetAsBox(transform.scale.x * 0.5f, transform.scale.y * 0.5f);
    
    b2FixtureDef fixtureDef;
    fixtureDef.shape = &shape;
    fixtureDef.density = rigidBody.density;
    fixtureDef.friction = rigidBody.friction;
    fixtureDef.restitution = rigidBody.restitution;
    fixtureDef.isSensor = rigidBody.isSensor;
    
    body->CreateFixture(&fixtureDef);
    
    m_entityToBody[entity] = body;
}

void PhysicsSystem::updateTransformFromPhysics(EntityID entity, Transform& transform, const RigidBody& rigidBody) {
    if (rigidBody.body) {
        b2Vec2 position = rigidBody.body->GetPosition();
        transform.position = {position.x, position.y};
        transform.rotation = rigidBody.body->GetAngle();
    }
}

void PhysicsSystem::updatePhysicsFromTransform(EntityID entity, const Transform& transform, RigidBody& rigidBody) {
    if (rigidBody.body) {
        rigidBody.body->SetTransform(b2Vec2(transform.position.x, transform.position.y), transform.rotation);
    }
}

void PhysicsSystem::updateRocketPhysics(EntityID entity, RocketComponent& rocket, RigidBody& rigidBody,
                                       const Atmosphere& atmosphere, const Aerodynamics& aero, float deltaTime) {
    if (!rigidBody.body) return;
    
    // Update fuel consumption
    updateFuelConsumption(rocket, deltaTime);
    
    // Apply thrust forces
    if (rocket.hasFuel()) {
        applyRocketThrust(rigidBody.body, rocket);
    }
    
    // Apply atmospheric drag
    b2Vec2 velocity = rigidBody.body->GetLinearVelocity();
    applyAtmosphericDrag(rigidBody.body, atmosphere, aero, {velocity.x, velocity.y});
    
    // Update body mass based on fuel consumption
    float totalMass = rocket.getTotalMass();
    for (b2Fixture* fixture = rigidBody.body->GetFixtureList(); fixture; fixture = fixture->GetNext()) {
        // Approximate mass distribution - in reality this would be more complex
        fixture->SetDensity(totalMass / 10.0f);  // Assuming ~10 m² area
    }
    rigidBody.body->ResetMassData();
}

void PhysicsSystem::applyRocketThrust(b2Body* body, const RocketComponent& rocket) {
    Math::Vec2 thrustVector = calculateThrustVector(rocket);
    body->ApplyForceToCenter(b2Vec2(thrustVector.x, thrustVector.y), true);
}

void PhysicsSystem::applyAtmosphericDrag(b2Body* body, const Atmosphere& atmosphere,
                                        const Aerodynamics& aero, const Math::Vec2& velocity) {
    float speed = glm::length(velocity);
    if (speed < 0.001f) return;  // Avoid division by zero
    
    Math::Vec2 dragDirection = -glm::normalize(velocity);
    float dragMagnitude = Math::calculateAtmosphericDrag(speed, atmosphere.density, aero.dragCoefficient, aero.crossSectionalArea);
    
    Math::Vec2 dragForce = dragDirection * dragMagnitude;
    body->ApplyForceToCenter(b2Vec2(dragForce.x, dragForce.y), true);
}

void PhysicsSystem::updateFuelConsumption(RocketComponent& rocket, float deltaTime) {
    if (!rocket.hasFuel() || rocket.currentThrust <= 0.0f) return;
    
    // Calculate fuel consumption based on current thrust
    float fuelConsumed = rocket.fuelConsumptionRate * rocket.currentThrust * deltaTime;
    rocket.currentFuelMass = std::max(0.0f, rocket.currentFuelMass - fuelConsumed);
    
    if (rocket.currentFuelMass <= 0.0f) {
        rocket.currentThrust = 0.0f;  // Engine cutoff when out of fuel
    }
}

Math::Vec2 PhysicsSystem::calculateThrustVector(const RocketComponent& rocket) const {
    if (!rocket.mainEngineActive || rocket.currentThrust <= 0.0f) {
        return {0.0f, 0.0f};
    }
    
    float thrustMagnitude = rocket.maxThrust * rocket.currentThrust;
    
    // Main engine thrust (pointing up with gimbal angle)
    float engineAngle = Math::HALF_PI + rocket.thrustAngle;  // Engine points up by default
    Math::Vec2 mainThrust = Math::polarToCartesian(engineAngle, thrustMagnitude);
    
    // TODO: Add RCS thrust contributions
    
    return mainThrust;
}

} // namespace RocketLander