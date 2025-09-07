#pragma once

#include "../core/math.h"
#include "../core/ecs.h"
#include <vector>
#include <array>
#include <memory>

struct GLFWwindow;

namespace RocketLander {

// Simple 2D shapes for basic rendering
struct Rectangle {
    Math::Vec2 position{0.0f, 0.0f};
    Math::Vec2 size{1.0f, 1.0f};
    float rotation{0.0f};  // radians
    Math::Vec3 color{1.0f, 1.0f, 1.0f};
};

struct Circle {
    Math::Vec2 position{0.0f, 0.0f};
    float radius{1.0f};
    Math::Vec3 color{1.0f, 1.0f, 1.0f};
};

struct Line {
    Math::Vec2 start{0.0f, 0.0f};
    Math::Vec2 end{1.0f, 1.0f};
    Math::Vec3 color{1.0f, 1.0f, 1.0f};
    float width{1.0f};
};

// Visual representation components for ECS
struct VisualRocket : public Component {
    Rectangle body;
    Rectangle nose;
    std::array<Rectangle, 4> fins;
    Math::Vec3 bodyColor{0.8f, 0.8f, 0.9f};     // Light gray
    Math::Vec3 noseColor{0.9f, 0.3f, 0.3f};     // Red
    Math::Vec3 finColor{0.6f, 0.6f, 0.7f};      // Darker gray
    bool showThrustFlame{false};
    float thrustLevel{0.0f};  // 0.0 to 1.0
};

struct VisualLandingPad : public Component {
    Circle outerRing;
    Circle innerRing;
    Rectangle platform;
    Math::Vec3 padColor{0.2f, 0.8f, 0.2f};      // Green
    Math::Vec3 targetColor{1.0f, 1.0f, 0.0f};   // Yellow
    bool isActive{false};
    float pulsePhase{0.0f};  // For pulsing animation
};

struct VisualParticle : public Component {
    Math::Vec2 position{0.0f, 0.0f};
    Math::Vec2 velocity{0.0f, 0.0f};
    Math::Vec3 color{1.0f, 0.5f, 0.0f};  // Orange flame
    float lifetime{1.0f};
    float maxLifetime{1.0f};
    float size{2.0f};
};

// Camera for 2D world view
struct Camera2D {
    Math::Vec2 position{0.0f, 0.0f};
    float zoom{1.0f};
    Math::Vec2 screenSize{1280.0f, 720.0f};
    
    Math::Mat4 getViewMatrix() const;
    Math::Mat4 getProjectionMatrix() const;
    Math::Vec2 worldToScreen(const Math::Vec2& worldPos) const;
    Math::Vec2 screenToWorld(const Math::Vec2& screenPos) const;
};

// Simple 2D renderer using software rendering (for now)
class BasicRenderer {
public:
    BasicRenderer();
    ~BasicRenderer();
    
    void initialize(GLFWwindow* window);
    void shutdown();
    
    // Frame management
    void beginFrame();
    void endFrame();
    
    // Camera controls
    void setCamera(const Camera2D& camera) { m_camera = camera; }
    const Camera2D& getCamera() const { return m_camera; }
    void followEntity(const Math::Vec2& position, float smoothing = 0.1f);
    
    // Shape rendering
    void drawRectangle(const Rectangle& rect);
    void drawCircle(const Circle& circle);
    void drawLine(const Line& line);
    
    // Game object rendering
    void drawRocket(const VisualRocket& rocket, const Math::Vec2& position, float rotation);
    void drawLandingPad(const VisualLandingPad& pad, const Math::Vec2& position);
    void drawParticle(const VisualParticle& particle);
    
    // Utility rendering
    void drawGrid(float gridSize = 50.0f, const Math::Vec3& color = {0.3f, 0.3f, 0.3f});
    void drawHorizon(float groundLevel = 0.0f, const Math::Vec3& groundColor = {0.4f, 0.2f, 0.1f});
    void drawTrajectory(const std::vector<Math::Vec2>& points, const Math::Vec3& color = {0.8f, 0.8f, 0.0f});
    
    // Debug rendering
    void drawText(const std::string& text, const Math::Vec2& position, const Math::Vec3& color = {1.0f, 1.0f, 1.0f});
    void drawDebugInfo(const std::string& info, int line = 0);
    
    // Screen management
    void resize(int width, int height);
    Math::Vec2 getScreenSize() const { return m_camera.screenSize; }
    
private:
    void updateCamera(float deltaTime);
    void renderToFramebuffer();
    void presentFrame();
    
    // Software rendering helpers
    void setPixel(int x, int y, const Math::Vec3& color);
    void drawPixel(const Math::Vec2& screenPos, const Math::Vec3& color);
    void drawLinePixels(const Math::Vec2& start, const Math::Vec2& end, const Math::Vec3& color);
    void fillCirclePixels(const Math::Vec2& center, float radius, const Math::Vec3& color);
    void fillRectPixels(const Math::Vec2& center, const Math::Vec2& size, float rotation, const Math::Vec3& color);
    
    GLFWwindow* m_window;
    Camera2D m_camera;
    
    // Framebuffer for software rendering (RGB bytes)
    std::vector<unsigned char> m_framebuffer;
    int m_width{1280};
    int m_height{720};
    
    // Debug info
    std::vector<std::string> m_debugLines;
    
    // Performance tracking
    float m_frameTime{0.0f};
    int m_frameCount{0};
    
    bool m_initialized{false};
};

// Rendering system that connects visuals to entities
class RenderingSystem {
public:
    RenderingSystem();
    ~RenderingSystem();
    
    void initialize(ECS& ecs, BasicRenderer& renderer);
    void update(float deltaTime, ECS& ecs, BasicRenderer& renderer);
    void shutdown();
    
    // Entity visual management
    void createRocketVisuals(EntityID rocket, ECS& ecs);
    void createLandingPadVisuals(EntityID pad, ECS& ecs, const Math::Vec2& position, float radius);
    void createParticleSystem(EntityID entity, ECS& ecs, const Math::Vec2& position);
    
    // Rendering passes
    void renderBackground(BasicRenderer& renderer);
    void renderWorld(ECS& ecs, BasicRenderer& renderer);
    void renderUI(ECS& ecs, BasicRenderer& renderer);
    void renderDebug(ECS& ecs, BasicRenderer& renderer);
    
    // Camera management
    void focusOnRocket(EntityID rocket, ECS& ecs, BasicRenderer& renderer);
    void updateCameraFollow(float deltaTime, ECS& ecs, BasicRenderer& renderer);
    
private:
    void updateRocketVisuals(EntityID rocket, ECS& ecs);
    void updateLandingPadVisuals(EntityID pad, ECS& ecs, float deltaTime);
    void updateParticles(ECS& ecs, float deltaTime);
    void createThrustParticles(const Math::Vec2& position, float thrustLevel, ECS& ecs);
    
    EntityID m_followEntity{INVALID_ENTITY};
    bool m_initialized{false};
    
    // Visual effect timers
    float m_landingPadPulse{0.0f};
    float m_particleSpawnTimer{0.0f};
    
    // Debug options
    bool m_showDebugInfo{true};
    bool m_showTrajectories{false};
    bool m_showGrid{true};
};

} // namespace RocketLander