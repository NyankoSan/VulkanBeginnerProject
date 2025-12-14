#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <stdexcept>
#include <vector>
#include <iostream>

#include "Utilities.h"

class VulkanRenderer
{
private:
	VkInstance instance;

	struct {
		VkPhysicalDevice physicalDevice;
		VkDevice logicalDevice;
	} mainDevice;

	VkQueue graphicsQueue;
public:
	int init();

	// Vulkan Functions
	// - Create Functions
	void createInstance();

	// - Get Functions
	void getPhysicalDevice();
	void createLogicalDevice();
	QueueFamilyIndices getQueueFamilies(VkPhysicalDevice);

	// - Support Functions
	bool checkInstanceExtensionSupported(std::vector<const char*>*);
	bool checkPhysicalDeviceSuitable(VkPhysicalDevice);
	void cleanup();
};

