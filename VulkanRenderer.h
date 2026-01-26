#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <stdexcept>
#include <vector>
#include <iostream>
#include <unordered_set>
#include <algorithm>
#include <fstream>

#include "Utilities.h"
#include "Window.h"
class VulkanRenderer
{
private:
	const std::vector<const char*> validationLayers = {
		"VK_LAYER_KHRONOS_validation"
	};
#ifdef NDEBUG
	const bool enableValidationLayers = false;
#else
	const bool enableValidationLayers = true;
#endif

	VkInstance instance;

	VkDebugUtilsMessengerEXT debugMessenger;

	struct {
		VkPhysicalDevice physicalDevice;
		VkDevice logicalDevice;
	} mainDevice;

	struct {
		VkQueue graphicsQueue;
		VkQueue presentationQueue;
	} queues;

	QueueFamilyIndices queueFamilyIndices;

	VkSurfaceKHR surface;

	VkSwapchainKHR swapchain;
	std::vector<VkImage> swapchainImages;
	VkFormat swapchainFormat;
	VkExtent2D swapchainExtent;

	std::vector<VkImageView> swapchainImageViews;

	VkRenderPass renderPass;
	VkPipelineLayout pipelineLayout;
	VkPipeline graphicsPipeline;

	std::vector<VkFramebuffer> swapchainFramebuffers;
	VkCommandPool commandPool;
	std::vector<VkCommandBuffer> commandBuffers;

	std::vector<VkSemaphore> acquireSemaphores;
	std::vector<VkSemaphore> submitSemaphores;
	std::vector<VkFence> inFlightFences;

	const int MAX_FRAMES_IN_FLIGHT = 2;

	uint32_t currentFrame = 0;
public:
	Window window;
	bool framebufferResized = false;

	int init();

	void drawFrame();

	// Vulkan Functions
	// - Create Functions
	void createInstance();
	void createLogicalDevice();
	void createSurface();
	void createSwapChain();
	void createImageViews();
	void createGraphicsPipeline();
	VkShaderModule createShaderModule(const std::vector<char>&);
	void createRenderPass();
	void createFramebuffers();
	void createCommandPool();
	void createCommandBuffers();
	void createSyncObjects();

	// - Get Functions
	void getPhysicalDevice();
	QueueFamilyIndices getQueueFamilies(VkPhysicalDevice);
	SwapChainDetails getSwapChainDetails(VkPhysicalDevice);

	// - Support Functions
	bool checkInstanceExtensionSupported(std::vector<const char*>&);
	bool checkDeviceExtensionSupported(VkPhysicalDevice, const std::vector<const char*>&);
	bool checkPhysicalDeviceSuitable(VkPhysicalDevice);
	void cleanup();
	VkSurfaceFormatKHR chooseBestSurfaceFormat(const std::vector<VkSurfaceFormatKHR>&);
	VkPresentModeKHR chooseBestPresentationMode(const std::vector<VkPresentModeKHR>&);
	VkExtent2D chooseImageResolution(const VkSurfaceCapabilitiesKHR&);
	void recordCommandBuffer(VkCommandBuffer, uint32_t);
	void recreateSwapchain();
	void cleanupSwapchain();

	// Debug
	bool checkValidationLayerSupport();
	void setupDebugMessenger();

	// Extension functions
	VkResult CreateDebugUtilsMessengerEXT(VkInstance, const VkDebugUtilsMessengerCreateInfoEXT*, const VkAllocationCallbacks*, VkDebugUtilsMessengerEXT*);
	void DestroyDebugUtilsMessengerEXT(VkInstance, VkDebugUtilsMessengerEXT, const VkAllocationCallbacks*);

	// Utility functions
	static std::vector<char> readFile(const std::string&);
};
