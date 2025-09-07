#include "basic_renderer.h"
#include "../physics/physics_system.h"  // For Transform component
#include <GLFW/glfw3.h>
#include <GL/gl.h>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <format>

namespace RocketLander {

// Camera2D implementation
Math::Mat4 Camera2D::getViewMatrix() const {
    Math::Mat4 view = Math::Mat4(1.0f);
    view = glm::translate(view, Math::Vec3(-position.x, -position.y, 0.0f));
    view = glm::scale(view, Math::Vec3(zoom, zoom, 1.0f));
    return view;
}

Math::Mat4 Camera2D::getProjectionMatrix() const {
    float halfWidth = screenSize.x * 0.5f;
    float halfHeight = screenSize.y * 0.5f;
    return glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, -1.0f, 1.0f);
}

Math::Vec2 Camera2D::worldToScreen(const Math::Vec2& worldPos) const {
    Math::Vec2 relativePos = (worldPos - position) * zoom;
    return Math::Vec2(relativePos.x + screenSize.x * 0.5f, 
                      screenSize.y * 0.5f - relativePos.y); // Flip Y for screen coordinates
}

Math::Vec2 Camera2D::screenToWorld(const Math::Vec2& screenPos) const {
    Math::Vec2 centered = Math::Vec2(screenPos.x - screenSize.x * 0.5f,
                                    screenSize.y * 0.5f - screenPos.y); // Flip Y back
    return position + centered / zoom;
}

// BasicRenderer implementation
BasicRenderer::BasicRenderer() {
}

BasicRenderer::~BasicRenderer() {
    shutdown();
}

void BasicRenderer::initialize(GLFWwindow* window) {
    m_window = window;
    
    // Get initial window size
    glfwGetFramebufferSize(window, &m_width, &m_height);
    
    // We need OpenGL for presentation, so create an OpenGL context
    glfwMakeContextCurrent(window);
    
    // Enable V-sync
    glfwSwapInterval(1);
    
    // Initialize framebuffer
    m_framebuffer.resize(m_width * m_height * 3); // RGB format
    
    // Initialize camera
    m_camera.screenSize = Math::Vec2(static_cast<float>(m_width), static_cast<float>(m_height));
    m_camera.position = Math::Vec2(0.0f, 50.0f); // Start looking at rocket spawn area
    m_camera.zoom = 2.0f; // Zoomed in view
    
    m_initialized = true;
    std::cout << std::format("Basic renderer initialized: {}x{}", m_width, m_height) << std::endl;
}

void BasicRenderer::shutdown() {
    if (m_initialized) {
        m_framebuffer.clear();
        m_initialized = false;
        std::cout << "Basic renderer shutdown" << std::endl;
    }
}

void BasicRenderer::beginFrame() {
    if (!m_initialized) return;
    
    // Clear framebuffer with sky gradient
    Math::Vec3 skyTop(0.3f, 0.6f, 1.0f);    // Bright blue
    Math::Vec3 skyBottom(0.9f, 0.95f, 1.0f); // Almost white
    
    for (int y = 0; y < m_height; ++y) {
        float t = static_cast<float>(y) / m_height;
        Math::Vec3 skyColor = Math::lerp(skyTop, skyBottom, t);
        
        for (int x = 0; x < m_width; ++x) {
            setPixel(x, y, skyColor);
        }
    }
    
    m_debugLines.clear();
}

void BasicRenderer::endFrame() {
    if (!m_initialized) return;
    
    presentFrame();
    ++m_frameCount;
}

void BasicRenderer::followEntity(const Math::Vec2& position, float smoothing) {
    Math::Vec2 targetPos = position;
    targetPos.y += 20.0f; // Offset camera slightly above the entity
    
    m_camera.position = Math::lerp(m_camera.position, targetPos, smoothing);
}

void BasicRenderer::drawRectangle(const Rectangle& rect) {
    Math::Vec2 screenPos = m_camera.worldToScreen(rect.position);
    Math::Vec2 screenSize = rect.size * m_camera.zoom;
    
    fillRectPixels(screenPos, screenSize, rect.rotation, rect.color);
}

void BasicRenderer::drawCircle(const Circle& circle) {
    Math::Vec2 screenPos = m_camera.worldToScreen(circle.position);
    float screenRadius = circle.radius * m_camera.zoom;
    
    fillCirclePixels(screenPos, screenRadius, circle.color);
}

void BasicRenderer::drawLine(const Line& line) {
    Math::Vec2 screenStart = m_camera.worldToScreen(line.start);
    Math::Vec2 screenEnd = m_camera.worldToScreen(line.end);
    
    drawLinePixels(screenStart, screenEnd, line.color);
}

void BasicRenderer::drawRocket(const VisualRocket& rocket, const Math::Vec2& position, float rotation) {
    // Draw rocket body
    Rectangle body = rocket.body;
    body.position = position;
    body.rotation = rotation;
    body.color = rocket.bodyColor;
    drawRectangle(body);
    
    // Draw rocket nose
    Rectangle nose = rocket.nose;
    nose.position = position + Math::Vec2(0.0f, body.size.y * 0.5f + nose.size.y * 0.5f);
    nose.rotation = rotation;
    nose.color = rocket.noseColor;
    drawRectangle(nose);
    
    // Draw fins
    for (int i = 0; i < 4; ++i) {
        Rectangle fin = rocket.fins[i];
        float angle = rotation + (i * Math::PI * 0.5f);
        Math::Vec2 finOffset = Math::polarToCartesian(angle, body.size.x * 0.6f);
        fin.position = position + finOffset;
        fin.rotation = rotation;
        fin.color = rocket.finColor;
        drawRectangle(fin);
    }
    
    // Draw thrust flame if active
    if (rocket.showThrustFlame && rocket.thrustLevel > 0.0f) {
        Math::Vec2 flamePos = position - Math::Vec2(0.0f, body.size.y * 0.5f + 5.0f);
        float flameHeight = 15.0f * rocket.thrustLevel;
        
        Rectangle flame;
        flame.position = flamePos;
        flame.size = Math::Vec2(3.0f, flameHeight);
        flame.rotation = rotation;
        flame.color = Math::Vec3(1.0f, 0.6f, 0.0f); // Orange flame
        drawRectangle(flame);
    }
}

void BasicRenderer::drawLandingPad(const VisualLandingPad& pad, const Math::Vec2& position) {
    // Draw platform base
    Rectangle platform = pad.platform;
    platform.position = position;
    platform.color = pad.padColor;
    drawRectangle(platform);
    
    // Draw outer ring
    Circle outer = pad.outerRing;
    outer.position = position;
    outer.color = pad.padColor;
    drawCircle(outer);
    
    // Draw inner target ring with pulsing effect
    Circle inner = pad.innerRing;
    inner.position = position;
    if (pad.isActive) {
        float pulse = (std::sin(pad.pulsePhase) + 1.0f) * 0.5f; // 0 to 1
        inner.color = Math::lerp(pad.targetColor, Math::Vec3(1.0f, 1.0f, 1.0f), pulse * 0.3f);
        inner.radius *= (1.0f + pulse * 0.1f); // Slightly grow/shrink
    } else {
        inner.color = pad.targetColor;
    }
    drawCircle(inner);
    
    // Draw crosshair
    Line horizontal, vertical;
    horizontal.start = position + Math::Vec2(-inner.radius, 0.0f);
    horizontal.end = position + Math::Vec2(inner.radius, 0.0f);
    horizontal.color = Math::Vec3(1.0f, 1.0f, 1.0f);
    
    vertical.start = position + Math::Vec2(0.0f, -inner.radius);
    vertical.end = position + Math::Vec2(0.0f, inner.radius);
    vertical.color = Math::Vec3(1.0f, 1.0f, 1.0f);
    
    drawLine(horizontal);
    drawLine(vertical);
}

void BasicRenderer::drawParticle(const VisualParticle& particle) {
    Circle p;
    p.position = particle.position;
    p.radius = particle.size * (particle.lifetime / particle.maxLifetime);
    p.color = particle.color * (particle.lifetime / particle.maxLifetime); // Fade out
    drawCircle(p);
}

void BasicRenderer::drawGrid(float gridSize, const Math::Vec3& color) {
    if (!m_initialized) return;
    
    // Calculate grid bounds based on camera
    Math::Vec2 topLeft = m_camera.screenToWorld(Math::Vec2(0.0f, 0.0f));
    Math::Vec2 bottomRight = m_camera.screenToWorld(m_camera.screenSize);
    
    // Draw vertical lines
    float startX = std::floor(topLeft.x / gridSize) * gridSize;
    float endX = std::ceil(bottomRight.x / gridSize) * gridSize;
    
    for (float x = startX; x <= endX; x += gridSize) {
        Line line;
        line.start = Math::Vec2(x, topLeft.y);
        line.end = Math::Vec2(x, bottomRight.y);
        line.color = color;
        drawLine(line);
    }
    
    // Draw horizontal lines
    float startY = std::floor(topLeft.y / gridSize) * gridSize;
    float endY = std::ceil(bottomRight.y / gridSize) * gridSize;
    
    for (float y = startY; y <= endY; y += gridSize) {
        Line line;
        line.start = Math::Vec2(topLeft.x, y);
        line.end = Math::Vec2(bottomRight.x, y);
        line.color = color;
        drawLine(line);
    }
}

void BasicRenderer::drawHorizon(float groundLevel, const Math::Vec3& groundColor) {
    if (!m_initialized) return;
    
    Math::Vec2 topLeft = m_camera.screenToWorld(Math::Vec2(0.0f, 0.0f));
    Math::Vec2 bottomRight = m_camera.screenToWorld(m_camera.screenSize);
    
    // Draw ground as filled rectangle below ground level
    if (groundLevel < bottomRight.y) {
        Rectangle ground;
        ground.position = Math::Vec2((topLeft.x + bottomRight.x) * 0.5f, groundLevel - 1000.0f);
        ground.size = Math::Vec2(bottomRight.x - topLeft.x + 100.0f, 2000.0f);
        ground.color = groundColor;
        drawRectangle(ground);
    }
    
    // Draw horizon line
    Line horizon;
    horizon.start = Math::Vec2(topLeft.x, groundLevel);
    horizon.end = Math::Vec2(bottomRight.x, groundLevel);
    horizon.color = Math::Vec3(0.8f, 0.6f, 0.4f);
    drawLine(horizon);
}

void BasicRenderer::drawDebugInfo(const std::string& info, int line) {
    if (line >= static_cast<int>(m_debugLines.size())) {
        m_debugLines.resize(line + 1);
    }
    m_debugLines[line] = info;
}

void BasicRenderer::resize(int width, int height) {
    m_width = width;
    m_height = height;
    m_camera.screenSize = Math::Vec2(static_cast<float>(width), static_cast<float>(height));
    m_framebuffer.resize(width * height * 3);  // RGB format
    glViewport(0, 0, width, height);
}

// Software rendering helpers
void BasicRenderer::setPixel(int x, int y, const Math::Vec3& color) {
    if (x >= 0 && x < m_width && y >= 0 && y < m_height) {
        int index = (y * m_width + x) * 3;
        m_framebuffer[index + 0] = static_cast<unsigned char>(Math::clamp(color.r * 255.0f, 0.0f, 255.0f));
        m_framebuffer[index + 1] = static_cast<unsigned char>(Math::clamp(color.g * 255.0f, 0.0f, 255.0f));
        m_framebuffer[index + 2] = static_cast<unsigned char>(Math::clamp(color.b * 255.0f, 0.0f, 255.0f));
    }
}

void BasicRenderer::drawLinePixels(const Math::Vec2& start, const Math::Vec2& end, const Math::Vec3& color) {
    int x0 = static_cast<int>(start.x);
    int y0 = static_cast<int>(start.y);
    int x1 = static_cast<int>(end.x);
    int y1 = static_cast<int>(end.y);
    
    // Bresenham's line algorithm
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    
    while (true) {
        setPixel(x0, y0, color);
        
        if (x0 == x1 && y0 == y1) break;
        
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void BasicRenderer::fillCirclePixels(const Math::Vec2& center, float radius, const Math::Vec3& color) {
    int cx = static_cast<int>(center.x);
    int cy = static_cast<int>(center.y);
    int r = static_cast<int>(radius);
    
    for (int y = -r; y <= r; ++y) {
        for (int x = -r; x <= r; ++x) {
            if (x * x + y * y <= r * r) {
                setPixel(cx + x, cy + y, color);
            }
        }
    }
}

void BasicRenderer::fillRectPixels(const Math::Vec2& center, const Math::Vec2& size, float rotation, const Math::Vec3& color) {
    int cx = static_cast<int>(center.x);
    int cy = static_cast<int>(center.y);
    int w = static_cast<int>(size.x);
    int h = static_cast<int>(size.y);
    
    // Debug output for rocket body drawing
    static int rectDebugCounter = 0;
    ++rectDebugCounter;
    if (rectDebugCounter % 300 == 0 && w > 6) { // Only for rocket body (bigger rectangles)
        std::cout << "Debug: Drawing rectangle at screen (" << cx << ", " << cy 
                  << ") size (" << w << ", " << h << ") color (" 
                  << color.r << ", " << color.g << ", " << color.b << ")" << std::endl;
    }
    
    // Simple axis-aligned rectangle for now (ignoring rotation)  
    for (int y = -h/2; y <= h/2; ++y) {
        for (int x = -w/2; x <= w/2; ++x) {
            setPixel(cx + x, cy + y, color);
        }
    }
}

void BasicRenderer::presentFrame() {
    // Clear with dark blue to distinguish from sky
    glClearColor(0.1f, 0.1f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    
    // Use immediate mode to draw a textured quad
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 1, 0, 1, -1, 1);
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    
    // Create temporary texture from framebuffer
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, m_width, m_height, 0, GL_RGB, GL_UNSIGNED_BYTE, m_framebuffer.data());
    
    // Draw fullscreen quad with texture
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, 1.0f); // Top-left
        glTexCoord2f(1.0f, 0.0f); glVertex2f(1.0f, 1.0f); // Top-right
        glTexCoord2f(1.0f, 1.0f); glVertex2f(1.0f, 0.0f); // Bottom-right
        glTexCoord2f(0.0f, 1.0f); glVertex2f(0.0f, 0.0f); // Bottom-left
    glEnd();
    
    glDeleteTextures(1, &texture);
    glDisable(GL_TEXTURE_2D);
    
    glfwSwapBuffers(m_window);
    
    static int frameCounter = 0;
    ++frameCounter;
    
    if (frameCounter % 300 == 0) { // Print every 5 seconds at 60fps
        std::cout << std::format("Software renderer: Frame {}, Camera at ({:.1f}, {:.1f})",
                                frameCounter, m_camera.position.x, m_camera.position.y) << std::endl;
    }
}

// RenderingSystem implementation
RenderingSystem::RenderingSystem() {
}

RenderingSystem::~RenderingSystem() {
    shutdown();
}

void RenderingSystem::initialize(ECS& ecs, BasicRenderer& renderer) {
    m_initialized = true;
    std::cout << "Rendering system initialized" << std::endl;
}

void RenderingSystem::update(float deltaTime, ECS& ecs, BasicRenderer& renderer) {
    if (!m_initialized) return;
    
    renderer.beginFrame();
    
    // Render in layers
    renderBackground(renderer);
    renderWorld(ecs, renderer);
    renderUI(ecs, renderer);
    renderDebug(ecs, renderer);
    
    // Update camera to follow rocket
    updateCameraFollow(deltaTime, ecs, renderer);
    
    // Update visual effects
    m_landingPadPulse += deltaTime * 3.0f; // 3 Hz pulse
    updateParticles(ecs, deltaTime);
    
    renderer.endFrame();
}

void RenderingSystem::shutdown() {
    if (m_initialized) {
        m_initialized = false;
        std::cout << "Rendering system shutdown" << std::endl;
    }
}

void RenderingSystem::createRocketVisuals(EntityID rocket, ECS& ecs) {
    VisualRocket visual;
    
    // Configure rocket appearance (Falcon 9 inspired)
    visual.body.size = Math::Vec2(3.66f, 47.0f); // Falcon 9 dimensions
    visual.nose.size = Math::Vec2(3.66f, 8.0f);
    
    for (auto& fin : visual.fins) {
        fin.size = Math::Vec2(2.0f, 6.0f);
    }
    
    ecs.addComponent(rocket, visual);
    std::cout << std::format("Created visual rocket for entity {}", rocket) << std::endl;
}

void RenderingSystem::createLandingPadVisuals(EntityID pad, ECS& ecs, const Math::Vec2& position, float radius) {
    VisualLandingPad visual;
    
    visual.platform.size = Math::Vec2(radius * 2.2f, radius * 0.5f);
    visual.outerRing.radius = radius;
    visual.innerRing.radius = radius * 0.6f;
    visual.isActive = true;
    visual.pulsePhase = m_landingPadPulse;
    
    ecs.addComponent(pad, visual);
    std::cout << std::format("Created visual landing pad for entity {} at ({:.1f}, {:.1f})", 
                            pad, position.x, position.y) << std::endl;
}

void RenderingSystem::renderBackground(BasicRenderer& renderer) {
    if (m_showGrid) {
        renderer.drawGrid(25.0f, Math::Vec3(0.2f, 0.2f, 0.3f));
    }
    renderer.drawHorizon(0.0f, Math::Vec3(0.4f, 0.3f, 0.2f));
}

void RenderingSystem::renderWorld(ECS& ecs, BasicRenderer& renderer) {
    // Render rockets - iterate through entities with Transform and VisualRocket components
    for (EntityID entity = 1; entity < 100; ++entity) { // Simple iteration for now
        if (ecs.hasComponent<Transform>(entity) && ecs.hasComponent<VisualRocket>(entity)) {
            const auto& transform = ecs.getComponent<Transform>(entity);
            const auto& visual = ecs.getComponent<VisualRocket>(entity);
            
            // Debug output every 2 seconds for rocket movement
            static int debugCounter = 0;
            ++debugCounter;
            if (debugCounter % 120 == 0) {
                Math::Vec2 screenPos = renderer.getCamera().worldToScreen(transform.position);
                std::cout << "Debug: Rocket entity " << entity << " at world pos (" 
                          << transform.position.x << ", " << transform.position.y 
                          << ") -> screen pos (" << screenPos.x << ", " << screenPos.y << ")" << std::endl;
                std::cout << "Camera: pos(" << renderer.getCamera().position.x << ", " 
                          << renderer.getCamera().position.y << "), zoom=" << renderer.getCamera().zoom << std::endl;
            }
            
            renderer.drawRocket(visual, transform.position, transform.rotation);
        }
    }
    
    // Render landing pads - iterate through entities with Transform and VisualLandingPad components  
    for (EntityID entity = 1; entity < 100; ++entity) {
        if (ecs.hasComponent<Transform>(entity) && ecs.hasComponent<VisualLandingPad>(entity)) {
            const auto& transform = ecs.getComponent<Transform>(entity);
            auto& visual = ecs.getComponent<VisualLandingPad>(entity);
            
            // Update pulsing animation
            visual.pulsePhase = m_landingPadPulse;
            
            renderer.drawLandingPad(visual, transform.position);
        }
    }
}

void RenderingSystem::renderUI(ECS& ecs, BasicRenderer& renderer) {
    // UI rendering would go here
}

void RenderingSystem::renderDebug(ECS& ecs, BasicRenderer& renderer) {
    if (m_showDebugInfo) {
        renderer.drawDebugInfo("RocketLander - Phase 3 Visual System", 0);
        renderer.drawDebugInfo(std::format("Camera: ({:.1f}, {:.1f}), Zoom: {:.2f}", 
                                          renderer.getCamera().position.x, 
                                          renderer.getCamera().position.y,
                                          renderer.getCamera().zoom), 1);
    }
}

void RenderingSystem::focusOnRocket(EntityID rocket, ECS& ecs, BasicRenderer& renderer) {
    m_followEntity = rocket;
}

void RenderingSystem::updateCameraFollow(float deltaTime, ECS& ecs, BasicRenderer& renderer) {
    if (m_followEntity != INVALID_ENTITY && ecs.hasComponent<Transform>(m_followEntity)) {
        const auto& transform = ecs.getComponent<Transform>(m_followEntity);
        renderer.followEntity(transform.position, 0.1f);
    }
}

void RenderingSystem::updateParticles(ECS& ecs, float deltaTime) {
    // Particle system updates would go here
}

} // namespace RocketLander