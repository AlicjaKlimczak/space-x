cmake_minimum_required(VERSION 3.20)
project(RocketLander VERSION 1.0.0 LANGUAGES CXX)

# Set C++23 standard
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find packages using system libraries
find_package(PkgConfig REQUIRED)

# Find Vulkan
find_package(Vulkan REQUIRED)

# Find OpenGL
find_package(OpenGL REQUIRED)

# Use pkg-config for GLFW
pkg_check_modules(GLFW3 REQUIRED glfw3)

# Check if Box2D is available
find_path(BOX2D_INCLUDE_DIR box2d/box2d.h 
    PATHS /usr/include /usr/local/include)

# Collect source files
file(GLOB_RECURSE SOURCES
    "src/*.cpp"
    "src/*.h"
)

# Remove files that require missing libraries
if(NOT BOX2D_INCLUDE_DIR)
    message(STATUS "Box2D not found, creating stub implementation")
    list(FILTER SOURCES EXCLUDE REGEX ".*physics.*")
endif()

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${Vulkan_INCLUDE_DIRS}
    ${GLFW3_INCLUDE_DIRS}
    /usr/include/glm
    ${BOX2D_INCLUDE_DIR}
)

# Link libraries
target_link_libraries(${PROJECT_NAME} 
    ${Vulkan_LIBRARIES}
    ${GLFW3_LIBRARIES}
    ${OPENGL_LIBRARIES}
)

# Add Box2D if available
if(BOX2D_INCLUDE_DIR)
    target_link_libraries(${PROJECT_NAME} box2d)
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAS_BOX2D=1)
else()
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAS_BOX2D=0)
endif()

# Compiler-specific options
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE 
        -Wall -Wextra -Wpedantic
        -Wno-unused-parameter
    )
endif()

# Debug/Release configurations
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(${PROJECT_NAME} PRIVATE DEBUG=1)
else()
    target_compile_definitions(${PROJECT_NAME} PRIVATE NDEBUG=1)
endif()