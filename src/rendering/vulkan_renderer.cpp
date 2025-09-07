#include "vulkan_renderer.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <set>
#include <algorithm>
#include <format>

namespace RocketLander {

VulkanRenderer::VulkanRenderer()
    : m_window(nullptr)
    , m_instance(VK_NULL_HANDLE)
    , m_debugMessenger(VK_NULL_HANDLE)
    , m_surface(VK_NULL_HANDLE)
    , m_physicalDevice(VK_NULL_HANDLE)
    , m_device(VK_NULL_HANDLE)
    , m_graphicsQueue(VK_NULL_HANDLE)
    , m_presentQueue(VK_NULL_HANDLE)
    , m_swapChain(VK_NULL_HANDLE)
    , m_renderPass(VK_NULL_HANDLE)
    , m_descriptorSetLayout(VK_NULL_HANDLE)
    , m_pipelineLayout(VK_NULL_HANDLE)
    , m_graphicsPipeline(VK_NULL_HANDLE)
    , m_commandPool(VK_NULL_HANDLE)
    , m_vertexBuffer(VK_NULL_HANDLE)
    , m_vertexBufferMemory(VK_NULL_HANDLE)
    , m_indexBuffer(VK_NULL_HANDLE)
    , m_indexBufferMemory(VK_NULL_HANDLE)
    , m_descriptorPool(VK_NULL_HANDLE)
    , m_currentFrame(0)
    , m_framebufferResized(false)
{
}

VulkanRenderer::~VulkanRenderer() {
    cleanup();
}

void VulkanRenderer::initialize(GLFWwindow* window) {
    m_window = window;
    
    std::cout << "Initializing Vulkan renderer..." << std::endl;
    
    // For now, just create a basic Vulkan instance
    // The full implementation would include all Vulkan setup
    createInstance();
    
    std::cout << "Basic Vulkan renderer initialized (minimal implementation)" << std::endl;
}

void VulkanRenderer::cleanup() {
    if (m_device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(m_device);
    }
    
    // Cleanup in reverse order
    if (m_device != VK_NULL_HANDLE) {
        vkDestroyDevice(m_device, nullptr);
        m_device = VK_NULL_HANDLE;
    }
    
    if (m_surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
        m_surface = VK_NULL_HANDLE;
    }
    
    if (m_instance != VK_NULL_HANDLE) {
        vkDestroyInstance(m_instance, nullptr);
        m_instance = VK_NULL_HANDLE;
    }
}

void VulkanRenderer::drawFrame() {
    // Basic frame rendering - for now just a placeholder
    // In a full implementation, this would:
    // 1. Wait for previous frame
    // 2. Acquire next image from swap chain
    // 3. Record command buffer
    // 4. Submit command buffer
    // 5. Present the image
}

void VulkanRenderer::waitIdle() {
    if (m_device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(m_device);
    }
}

void VulkanRenderer::createInstance() {
    // Check validation layer support
    if (ENABLE_VALIDATION_LAYERS && !checkValidationLayerSupport()) {
        throw std::runtime_error("Validation layers requested, but not available!");
    }
    
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "RocketLander";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "RocketLander Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_3;
    
    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    
    auto extensions = getRequiredExtensions();
    createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();
    
    if (ENABLE_VALIDATION_LAYERS) {
        createInfo.enabledLayerCount = static_cast<uint32_t>(m_validationLayers.size());
        createInfo.ppEnabledLayerNames = m_validationLayers.data();
    } else {
        createInfo.enabledLayerCount = 0;
    }
    
    if (vkCreateInstance(&createInfo, nullptr, &m_instance) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create Vulkan instance!");
    }
    
    std::cout << "Vulkan instance created successfully" << std::endl;
}

std::vector<const char*> VulkanRenderer::getRequiredExtensions() {
    uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
    
    std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
    
    if (ENABLE_VALIDATION_LAYERS) {
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }
    
    return extensions;
}

bool VulkanRenderer::checkValidationLayerSupport() {
    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    
    std::vector<VkLayerProperties> availableLayers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());
    
    for (const char* layerName : m_validationLayers) {
        bool layerFound = false;
        
        for (const auto& layerProperties : availableLayers) {
            if (strcmp(layerName, layerProperties.layerName) == 0) {
                layerFound = true;
                break;
            }
        }
        
        if (!layerFound) {
            return false;
        }
    }
    
    return true;
}

// Placeholder implementations for other methods
void VulkanRenderer::setupDebugMessenger() { /* TODO */ }
void VulkanRenderer::createSurface() { /* TODO */ }
void VulkanRenderer::pickPhysicalDevice() { /* TODO */ }
void VulkanRenderer::createLogicalDevice() { /* TODO */ }
void VulkanRenderer::createSwapChain() { /* TODO */ }
void VulkanRenderer::createImageViews() { /* TODO */ }
void VulkanRenderer::createRenderPass() { /* TODO */ }
void VulkanRenderer::createDescriptorSetLayout() { /* TODO */ }
void VulkanRenderer::createGraphicsPipeline() { /* TODO */ }
void VulkanRenderer::createFramebuffers() { /* TODO */ }
void VulkanRenderer::createCommandPool() { /* TODO */ }
void VulkanRenderer::createVertexBuffer() { /* TODO */ }
void VulkanRenderer::createIndexBuffer() { /* TODO */ }
void VulkanRenderer::createUniformBuffers() { /* TODO */ }
void VulkanRenderer::createDescriptorPool() { /* TODO */ }
void VulkanRenderer::createDescriptorSets() { /* TODO */ }
void VulkanRenderer::createCommandBuffers() { /* TODO */ }
void VulkanRenderer::createSyncObjects() { /* TODO */ }
void VulkanRenderer::recreateSwapChain() { /* TODO */ }
void VulkanRenderer::cleanupSwapChain() { /* TODO */ }
void VulkanRenderer::recordCommandBuffer(VkCommandBuffer, uint32_t) { /* TODO */ }
void VulkanRenderer::updateUniformBuffer(uint32_t) { /* TODO */ }

VkShaderModule VulkanRenderer::createShaderModule(const std::vector<char>&) {
    return VK_NULL_HANDLE; // TODO
}

QueueFamilyIndices VulkanRenderer::findQueueFamilies(VkPhysicalDevice) {
    return {}; // TODO
}

bool VulkanRenderer::checkDeviceExtensionSupport(VkPhysicalDevice) {
    return true; // TODO
}

SwapChainSupportDetails VulkanRenderer::querySwapChainSupport(VkPhysicalDevice) {
    return {}; // TODO
}

VkSurfaceFormatKHR VulkanRenderer::chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>&) {
    return {}; // TODO
}

VkPresentModeKHR VulkanRenderer::chooseSwapPresentMode(const std::vector<VkPresentModeKHR>&) {
    return VK_PRESENT_MODE_FIFO_KHR; // TODO
}

VkExtent2D VulkanRenderer::chooseSwapExtent(const VkSurfaceCapabilitiesKHR&) {
    return {}; // TODO
}

bool VulkanRenderer::isDeviceSuitable(VkPhysicalDevice) {
    return true; // TODO
}

void VulkanRenderer::createBuffer(VkDeviceSize, VkBufferUsageFlags, VkMemoryPropertyFlags,
                                 VkBuffer&, VkDeviceMemory&) {
    // TODO
}

void VulkanRenderer::copyBuffer(VkBuffer, VkBuffer, VkDeviceSize) {
    // TODO
}

uint32_t VulkanRenderer::findMemoryType(uint32_t, VkMemoryPropertyFlags) {
    return 0; // TODO
}

VkBool32 VulkanRenderer::debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                                      VkDebugUtilsMessageTypeFlagsEXT messageType,
                                      const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
                                      void* pUserData) {
    std::cerr << "Validation layer: " << pCallbackData->pMessage << std::endl;
    return VK_FALSE;
}

} // namespace RocketLander