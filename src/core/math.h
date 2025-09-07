#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtx/rotate_vector.hpp>
#include <glm/gtx/vector_angle.hpp>
#include <numbers>

namespace RocketLander::Math {

// Common constants
constexpr float PI = std::numbers::pi_v<float>;
constexpr float TWO_PI = 2.0f * PI;
constexpr float HALF_PI = PI * 0.5f;
constexpr float DEG_TO_RAD = PI / 180.0f;
constexpr float RAD_TO_DEG = 180.0f / PI;

// Common types
using Vec2 = glm::vec2;
using Vec3 = glm::vec3;
using Vec4 = glm::vec4;
using Mat3 = glm::mat3;
using Mat4 = glm::mat4;
using Quat = glm::quat;

// Physics constants (realistic values)
constexpr float EARTH_GRAVITY = 9.81f;          // m/s²
constexpr float MOON_GRAVITY = 1.62f;           // m/s²
constexpr float MARS_GRAVITY = 3.71f;           // m/s²
constexpr float EUROPA_GRAVITY = 1.314f;        // m/s²
constexpr float TITAN_GRAVITY = 1.352f;         // m/s²

constexpr float EARTH_ATMOSPHERE = 1.0f;        // Relative density
constexpr float MARS_ATMOSPHERE = 0.01f;        // ~1% of Earth
constexpr float TITAN_ATMOSPHERE = 4.0f;        // ~4x Earth density

// Utility functions
inline float clamp(float value, float min, float max) {
    return std::max(min, std::min(value, max));
}

inline float lerp(float a, float b, float t) {
    return a + t * (b - a);
}

inline Vec2 lerp(const Vec2& a, const Vec2& b, float t) {
    return a + t * (b - a);
}

inline Vec3 lerp(const Vec3& a, const Vec3& b, float t) {
    return a + t * (b - a);
}

inline float smoothstep(float edge0, float edge1, float x) {
    float t = clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Physics helpers
inline float calculateAtmosphericDrag(float velocity, float density, float dragCoeff, float area) {
    return 0.5f * density * velocity * velocity * dragCoeff * area;
}

inline Vec2 polarToCartesian(float angle, float magnitude) {
    return Vec2(std::cos(angle) * magnitude, std::sin(angle) * magnitude);
}

inline float cartesianToPolar(const Vec2& vec) {
    return std::atan2(vec.y, vec.x);
}

// Transform utilities
inline Mat4 createTransform(const Vec3& position, const Quat& rotation, const Vec3& scale) {
    Mat4 translation = glm::translate(Mat4(1.0f), position);
    Mat4 rotationMat = glm::mat4_cast(rotation);
    Mat4 scaleMat = glm::scale(Mat4(1.0f), scale);
    return translation * rotationMat * scaleMat;
}

} // namespace RocketLander::Math