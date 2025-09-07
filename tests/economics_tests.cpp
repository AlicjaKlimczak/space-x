#include <gtest/gtest.h>
#include "../src/core/math.h"

// Basic placeholder tests for economics system
// Will be expanded when economics components are implemented

using namespace RocketLander;

TEST(EconomicsTest, MathConstants) {
    EXPECT_FLOAT_EQ(Math::PI, 3.14159265f);
    EXPECT_FLOAT_EQ(Math::DEG_TO_RAD, Math::PI / 180.0f);
    EXPECT_FLOAT_EQ(Math::RAD_TO_DEG, 180.0f / Math::PI);
}

TEST(EconomicsTest, PlanetGravityConstants) {
    EXPECT_FLOAT_EQ(Math::EARTH_GRAVITY, 9.81f);
    EXPECT_FLOAT_EQ(Math::MOON_GRAVITY, 1.62f);
    EXPECT_FLOAT_EQ(Math::MARS_GRAVITY, 3.71f);
    EXPECT_LT(Math::MOON_GRAVITY, Math::MARS_GRAVITY);
    EXPECT_LT(Math::MARS_GRAVITY, Math::EARTH_GRAVITY);
}

TEST(EconomicsTest, UtilityFunctions) {
    EXPECT_FLOAT_EQ(Math::clamp(5.0f, 0.0f, 10.0f), 5.0f);
    EXPECT_FLOAT_EQ(Math::clamp(-5.0f, 0.0f, 10.0f), 0.0f);
    EXPECT_FLOAT_EQ(Math::clamp(15.0f, 0.0f, 10.0f), 10.0f);
    
    EXPECT_FLOAT_EQ(Math::lerp(0.0f, 10.0f, 0.5f), 5.0f);
    EXPECT_FLOAT_EQ(Math::lerp(0.0f, 10.0f, 0.0f), 0.0f);
    EXPECT_FLOAT_EQ(Math::lerp(0.0f, 10.0f, 1.0f), 10.0f);
}