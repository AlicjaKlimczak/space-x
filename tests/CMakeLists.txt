find_package(GTest REQUIRED)

# Physics tests
add_executable(physics_tests physics_tests.cpp)
target_link_libraries(physics_tests 
    GTest::gtest_main
    box2d::box2d
    glm::glm
)

# Economics tests
add_executable(economics_tests economics_tests.cpp)
target_link_libraries(economics_tests 
    GTest::gtest_main
    glm::glm
)

# Integration tests
add_executable(integration_tests integration_tests.cpp)
target_link_libraries(integration_tests 
    GTest::gtest_main
    Vulkan::Vulkan
    glfw
    glm::glm
    box2d::box2d
)

# Add tests to CTest
add_test(NAME PhysicsTests COMMAND physics_tests)
add_test(NAME EconomicsTests COMMAND economics_tests)
add_test(NAME IntegrationTests COMMAND integration_tests)