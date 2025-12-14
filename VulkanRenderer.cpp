#include "VulkanRenderer.h"

int VulkanRenderer::init()
{
	try {
		createInstance();
		getPhysicalDevice();
		createLogicalDevice();
		return EXIT_SUCCESS;
	}
	catch (const std::runtime_error& e) {
		std::cout << e.what() << std::endl;
		return EXIT_FAILURE;
	}
}

void VulkanRenderer::createInstance()
{
	// ================== CREATE APPLICATION INFORMATION ================== //
	
	// Information about the application itself
	// For developer convenience, does not affect the program
	VkApplicationInfo appInfo = {};
	appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.pApplicationName = "Vulkan App";					// Custom name of the application
	appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);		// Custom version number of the application
	appInfo.pEngineName = "No Engine";							// Custom engine name if we are developing our own engine
	appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);			// We don't have an engine lol
	appInfo.apiVersion = VK_API_VERSION_1_4;					// Vulkan version

	// ================== CREATE INSTANCE ================== //
	
	// Structs are aggregate classes, which are basically classese that only have public
	// members (attributes) and no manually defined constructor so it can be initialized
	// with the curly brace syntax. Without curly braces, it will be populated with
	// garbage data
	VkInstanceCreateInfo createInfo{};

	// Structure type, is just the type of the structure. Probably used to differentiate
	// the type of data being passed in. Quite straightforward. Apparently reflection
	// in C++ is not strong so we need this.
	createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;

	// p stands for pointer
	createInfo.pNext = nullptr;
	createInfo.flags = 0;
	createInfo.pApplicationInfo = &appInfo;

	// TODO: Set up validation layers that Instance will use
	createInfo.enabledLayerCount = 0;
	createInfo.ppEnabledLayerNames = nullptr;
	
	// Create list to hold instance extensions
	std::vector<const char*> instanceExtensions;

	// Set up extensions Instance will use
	uint32_t glfwExtensionCount = 0;				// GLFW may require multiple extensions
	const char** glfwExtensions;					// Extensions passed as array of cstrings, pointer ot pointer
	glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

	for (size_t i = 0; i < glfwExtensionCount; i++) 
	{
		instanceExtensions.push_back(glfwExtensions[i]);
	}

	if (!checkInstanceExtensionSupported(&instanceExtensions))
	{
		throw std::runtime_error("VkInstance does not support required extensions!");
	}

	createInfo.enabledExtensionCount = static_cast<uint32_t>(instanceExtensions.size());
	createInfo.ppEnabledExtensionNames = instanceExtensions.data();

	// Create instance
	VkResult result;
	result = vkCreateInstance(&createInfo, nullptr, &instance);

	if (result != VK_SUCCESS) 
	{
		throw std::runtime_error("Failed to create a vulkan instance");
	}
}

void VulkanRenderer::getPhysicalDevice()
{
	// Iterate over physical devices to pick one
	uint32_t deviceCount = 0;
	vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);

	// This will probably not happen since we already checked the extensions
	if (deviceCount == 0) 
	{
		throw std::runtime_error("No GPU that supports Vulkan Instance");
	}

	std::vector<VkPhysicalDevice> physicalDevices(deviceCount);
	vkEnumeratePhysicalDevices(instance, &deviceCount, physicalDevices.data());

	const VkPhysicalDevice *selectedDevice = nullptr;
	for (const auto& device : physicalDevices) {
		if (checkPhysicalDeviceSuitable(device)) 
		{
			selectedDevice = &device;
			break;
		}
	}

	if (selectedDevice == NULL) 
	{
		throw std::runtime_error("No suitable devices found");
	}
	// To make this easy, we can just select the first device
	mainDevice.physicalDevice = *selectedDevice;

}

void VulkanRenderer::createLogicalDevice()
{
	VkDeviceCreateInfo createInfo{};

	createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	createInfo.pNext = nullptr;
	createInfo.flags = 0;

	// Queues the logical device needs to create and the information to do so
	// We are only using one queue at the moment.
	createInfo.queueCreateInfoCount = 1;
	
	// Create the Queue Create Info for the single queue
	VkDeviceQueueCreateInfo queueCreateInfos{};
	queueCreateInfos.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	queueCreateInfos.pNext = nullptr;
	queueCreateInfos.flags = 0;
	
	QueueFamilyIndices indices = getQueueFamilies(mainDevice.physicalDevice);
	queueCreateInfos.queueFamilyIndex = indices.graphicsFamily;
	queueCreateInfos.queueCount = 1;
	float priority = 1.0f;
	queueCreateInfos.pQueuePriorities = &priority;

	// Loop over the queues we are using and add the info
	createInfo.pQueueCreateInfos = &queueCreateInfos;

	// Back to createInfo
	createInfo.enabledExtensionCount = 0;
	createInfo.ppEnabledExtensionNames = nullptr;

	// Physical device features the logical device will be using
	VkPhysicalDeviceFeatures deviceFeatures{};
	
	createInfo.pEnabledFeatures = &deviceFeatures;
	
	VkResult result;
	result = vkCreateDevice(mainDevice.physicalDevice, &createInfo, nullptr, &mainDevice.logicalDevice);

	if (result != VK_SUCCESS) 
	{
		throw std::runtime_error("Failed to create logical device");
	}

	// Get access to the queue that was created
	// I guess that it maps the physical device queue family index to the same index in the logical device

	vkGetDeviceQueue(mainDevice.logicalDevice, indices.graphicsFamily, 0, &graphicsQueue);

}

QueueFamilyIndices VulkanRenderer::getQueueFamilies(VkPhysicalDevice device)
{
	QueueFamilyIndices queueFamilyIndices;
	
	uint32_t queueFamilyCount = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

	std::vector<VkQueueFamilyProperties> queueFamilyProperties(queueFamilyCount);
	vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilyProperties.data());

	int index = 0;
	for (const auto &queueFamilyProperty : queueFamilyProperties) 
	{
		// Check if it is a graphics queue
		if (queueFamilyProperty.queueCount > 0 
			&& queueFamilyProperty.queueFlags & VK_QUEUE_GRAPHICS_BIT
			&& queueFamilyIndices.graphicsFamily == -1) 
		{
			queueFamilyIndices.graphicsFamily = index;
		}
		if (queueFamilyIndices.isValid()) {
			break;
		}

		index++;
	}

	return queueFamilyIndices;
}

bool VulkanRenderer::checkInstanceExtensionSupported(std::vector<const char*>* checkExtensions)
{
	uint32_t extensionCount = 0;

	// We don't care about which layer of the program the extensions are retrieved from
	// Apparently we need to get the number of extensions to create an array to
	// store the properties of the extensions that is the correct size
	vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);

	// Create list of VkExtensionProperties using count
	std::vector<VkExtensionProperties> extensionProperties(extensionCount);
	vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, extensionProperties.data());

	// Check if given extensions are in list of available extensions
	for (const auto& checkExtension : *checkExtensions) 
	{
		bool hasExtension = false;
		for (const auto &extensionProperty : extensionProperties) {
			if (strcmp(extensionProperty.extensionName, checkExtension) == 0)
			{
				hasExtension = true;
				break;
			}
		}
		if (!hasExtension)
		{
			std::cout << checkExtension << " was not found " << std::endl;
			return false;
		}
	}
	return true;
}

bool VulkanRenderer::checkPhysicalDeviceSuitable(VkPhysicalDevice device)
{
	// Information about the device itself
	VkPhysicalDeviceProperties deviceProperties;
	vkGetPhysicalDeviceProperties(device, &deviceProperties);
	
	// Information about what the device can do (geo shader, tess shader, wide lines, etc.)
	VkPhysicalDeviceFeatures deviceFeatures;
	vkGetPhysicalDeviceFeatures(device, &deviceFeatures);

	// Check Queue Families
	QueueFamilyIndices queueFamilyIndices = getQueueFamilies(device);

	return queueFamilyIndices.isValid();
}

void VulkanRenderer::cleanup()
{
	vkDestroyDevice(mainDevice.logicalDevice, nullptr);
	vkDestroyInstance(instance, nullptr);
}
