#include "engine.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>
#include <format>

namespace RocketLander {

Engine::Engine() 
    : m_window(nullptr)
    , m_running(false)
    , m_framebufferResized(false)
    , m_lastFrameTime(std::chrono::steady_clock::now())
{
}

Engine::~Engine() {
    shutdown();
}

void Engine::initialize() {
    std::cout << "Initializing RocketLander Engine..." << std::endl;
    
    initializeWindow();
    initializeRenderer();
    initializePhysics();
    initializeECS();
    initializeGameState();
    
    m_running = true;
    std::cout << "Engine initialized successfully!" << std::endl;
}

void Engine::run() {
    std::cout << "Starting main game loop..." << std::endl;
    
    while (m_running && !glfwWindowShouldClose(m_window)) {
        auto currentTime = std::chrono::steady_clock::now();
        float deltaTime = std::chrono::duration<float>(currentTime - m_lastFrameTime).count();
        m_lastFrameTime = currentTime;
        
        processEvents();
        update(deltaTime);
        render();
    }
}

void Engine::shutdown() {
    if (m_window) {
        std::cout << "Shutting down engine..." << std::endl;
        
        // Shutdown systems in reverse order
        m_gameState.reset();
        m_ecs.reset();
        m_physics.reset();
        m_renderer.reset();
        
        glfwDestroyWindow(m_window);
        m_window = nullptr;
        glfwTerminate();
        
        std::cout << "Engine shutdown complete." << std::endl;
    }
}

void Engine::initializeWindow() {
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialize GLFW");
    }
    
    // Use OpenGL compatibility profile for immediate mode rendering
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    
    m_window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE, nullptr, nullptr);
    if (!m_window) {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window");
    }
    
    // Set callbacks
    glfwSetWindowUserPointer(m_window, this);
    glfwSetFramebufferSizeCallback(m_window, framebufferResizeCallback);
    glfwSetKeyCallback(m_window, keyCallback);
    glfwSetMouseButtonCallback(m_window, mouseButtonCallback);
    
    std::cout << std::format("Created window {}x{}", WINDOW_WIDTH, WINDOW_HEIGHT) << std::endl;
}

void Engine::initializeRenderer() {
    // Initialize Vulkan renderer
    m_renderer = std::make_unique<VulkanRenderer>();
    m_renderer->initialize(m_window);
    
    // Initialize basic renderer for visuals
    m_basicRenderer = std::make_unique<BasicRenderer>();
    m_basicRenderer->initialize(m_window);
    
    std::cout << "Vulkan and basic renderers initialized" << std::endl;
}

void Engine::initializePhysics() {
    m_physics = std::make_unique<PhysicsSystem>();
    m_physics->initialize();
    std::cout << "Box2D physics system initialized" << std::endl;
}

void Engine::initializeECS() {
    m_ecs = std::make_unique<ECS>();
    
    // Register physics components
    m_ecs->registerComponent<Transform>();
    m_ecs->registerComponent<RigidBody>();
    m_ecs->registerComponent<RocketComponent>();
    m_ecs->registerComponent<Atmosphere>();
    m_ecs->registerComponent<Aerodynamics>();
    
    // Register economics components
    m_ecs->registerComponent<CompanyFinances>();
    m_ecs->registerComponent<ResearchData>();
    
    // Register visual components
    m_ecs->registerComponent<VisualRocket>();
    m_ecs->registerComponent<VisualLandingPad>();
    m_ecs->registerComponent<VisualParticle>();
    
    std::cout << "ECS initialized with all component types registered" << std::endl;
}

void Engine::initializeGameState() {
    // Initialize economics system first
    m_economics = std::make_unique<EconomicsSystem>();
    m_economics->initialize(*m_ecs);
    
    // Initialize contracts system
    m_contracts = std::make_unique<ContractsSystem>();
    m_contracts->initialize(*m_ecs);
    
    // Initialize rendering system
    m_renderingSystem = std::make_unique<RenderingSystem>();
    m_renderingSystem->initialize(*m_ecs, *m_basicRenderer);
    
    // Initialize game state
    m_gameState = std::make_unique<GameState>();
    m_gameState->initialize(*m_ecs, *m_physics);
    
    // Set up visual components for existing entities
    if (m_gameState->getPlayerRocket() != INVALID_ENTITY) {
        m_renderingSystem->createRocketVisuals(m_gameState->getPlayerRocket(), *m_ecs);
        m_renderingSystem->focusOnRocket(m_gameState->getPlayerRocket(), *m_ecs, *m_basicRenderer);
    }
    
    std::cout << "Game state, economics, contracts, and rendering systems initialized" << std::endl;
}

void Engine::processEvents() {
    glfwPollEvents();
}

void Engine::update(float deltaTime) {
    // Update economics system
    if (m_economics && m_ecs) {
        m_economics->update(deltaTime, *m_ecs);
    }
    
    // Update contracts system
    if (m_contracts && m_ecs && m_economics) {
        m_contracts->update(deltaTime, *m_ecs, *m_economics);
    }
    
    // Update game state
    if (m_gameState && m_ecs && m_physics) {
        m_gameState->update(deltaTime, *m_ecs, *m_physics);
    }
    
    // Update physics system
    if (m_physics && m_ecs) {
        m_physics->update(deltaTime, *m_ecs);
    }
    
    // Update rendering system
    if (m_renderingSystem && m_ecs && m_basicRenderer) {
        m_renderingSystem->update(deltaTime, *m_ecs, *m_basicRenderer);
    }
    
    // Print FPS every second for now
    static float accumulatedTime = 0.0f;
    accumulatedTime += deltaTime;
    
    if (accumulatedTime >= 1.0f) {
        int fps = static_cast<int>(1.0f / deltaTime);
        std::cout << std::format("FPS: {}, Delta: {:.3f}ms", fps, deltaTime * 1000.0f) << std::endl;
        accumulatedTime = 0.0f;
    }
}

void Engine::render() {
    // Rendering is handled by the rendering system in update()
    // This is called after all systems have been updated
}

void Engine::framebufferResizeCallback(GLFWwindow* window, int width, int height) {
    auto engine = reinterpret_cast<Engine*>(glfwGetWindowUserPointer(window));
    engine->m_framebufferResized = true;
    std::cout << std::format("Window resized to {}x{}", width, height) << std::endl;
}

void Engine::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    auto engine = reinterpret_cast<Engine*>(glfwGetWindowUserPointer(window));
    
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        engine->m_running = false;
    }
    
    // Pass input to game state
    if (engine->m_gameState) {
        engine->m_gameState->handleKeyInput(key, action);
    }
}

void Engine::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    // TODO: Handle mouse input for UI interaction
}

} // namespace RocketLander