#pragma once

#include <memory>
#include <chrono>

#include "../rendering/vulkan_renderer.h"
#include "../rendering/basic_renderer.h"
#include "../physics/physics_system.h"
#include "../game/game_state.h"
#include "../economics/company.h"
#include "../economics/contracts.h"
#include "ecs.h"

// Forward declarations
struct GLFWwindow;

namespace RocketLander {

class Engine {
public:
    Engine();
    ~Engine();
    
    void initialize();
    void run();
    void shutdown();
    
    // Non-copyable, non-movable
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
    Engine(Engine&&) = delete;
    Engine& operator=(Engine&&) = delete;

private:
    void initializeWindow();
    void initializeRenderer();
    void initializePhysics();
    void initializeECS();
    void initializeGameState();
    
    void processEvents();
    void update(float deltaTime);
    void render();
    
    static void framebufferResizeCallback(GLFWwindow* window, int width, int height);
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    
    GLFWwindow* m_window;
    std::unique_ptr<VulkanRenderer> m_renderer;
    std::unique_ptr<BasicRenderer> m_basicRenderer;
    std::unique_ptr<RenderingSystem> m_renderingSystem;
    std::unique_ptr<PhysicsSystem> m_physics;
    std::unique_ptr<ECS> m_ecs;
    std::unique_ptr<GameState> m_gameState;
    std::unique_ptr<EconomicsSystem> m_economics;
    std::unique_ptr<ContractsSystem> m_contracts;
    
    bool m_running;
    bool m_framebufferResized;
    
    std::chrono::steady_clock::time_point m_lastFrameTime;
    
    // Window settings
    static constexpr int WINDOW_WIDTH = 1280;
    static constexpr int WINDOW_HEIGHT = 720;
    static constexpr const char* WINDOW_TITLE = "RocketLander - C++23 Space Business Simulation";
};

} // namespace RocketLander