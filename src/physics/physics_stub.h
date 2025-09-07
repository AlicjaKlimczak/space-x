#pragma once

// Stub implementations for when Box2D is not available

#if !HAS_BOX2D

#include "../core/math.h"
#include <memory>

// Mock Box2D types
struct b2Vec2 {
    float x, y;
    b2Vec2() : x(0), y(0) {}
    b2Vec2(float x_, float y_) : x(x_), y(y_) {}
};

struct b2Body {
    b2Vec2 position{0, 0};
    float angle = 0;
    b2Vec2 velocity{0, 0};
    
    void SetTransform(const b2Vec2& pos, float a) { position = pos; angle = a; }
    b2Vec2 GetPosition() const { return position; }
    float GetAngle() const { return angle; }
    b2Vec2 GetLinearVelocity() const { return velocity; }
    void ApplyForceToCenter(const b2Vec2& force, bool wake) { /* stub */ }
    void ResetMassData() { /* stub */ }
    void* GetFixtureList() { return nullptr; }
};

struct b2BodyDef {
    enum Type { b2_staticBody, b2_dynamicBody };
    Type type = b2_dynamicBody;
    b2Vec2 position{0, 0};
    float angle = 0;
};

struct b2PolygonShape {
    void SetAsBox(float hx, float hy) { /* stub */ }
};

struct b2FixtureDef {
    void* shape = nullptr;
    float density = 1.0f;
    float friction = 0.3f;
    float restitution = 0.0f;
    bool isSensor = false;
};

struct b2Fixture {
    void SetDensity(float d) { /* stub */ }
    b2Fixture* GetNext() { return nullptr; }
};

struct b2World {
    b2World(const b2Vec2& gravity) { /* stub */ }
    void Step(float timeStep, int velocityIterations, int positionIterations) { /* stub */ }
    void SetGravity(const b2Vec2& gravity) { /* stub */ }
    b2Vec2 GetGravity() const { return {0, -9.81f}; }
    b2Body* CreateBody(const b2BodyDef* def) { return new b2Body(); }
    void DestroyBody(b2Body* body) { delete body; }
};

#endif // !HAS_BOX2D