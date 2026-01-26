#include "VulkanRenderer.h"

// ==================== UTILITY FUNCTIONS ==================== //
static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
	VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
	VkDebugUtilsMessageTypeFlagsEXT messageType,
	const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
	void* pUserData) {

	std::cerr << "validation layer: " << pCallbackData->pMessage << std::endl;

	return VK_FALSE;
}

static void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT &createInfo) {
	createInfo = {};
	createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
	createInfo.pNext = nullptr;
	createInfo.flags = 0;
	createInfo.messageSeverity =
		VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT
		| VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
		/*| VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT
		| VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT;*/
	createInfo.messageType =
		VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT
		| VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT
		| VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
	createInfo.pfnUserCallback = debugCallback;
	createInfo.pUserData = nullptr;
}

static void framebufferResizeCallback(GLFWwindow* window, int width, int height) {
	auto app = reinterpret_cast<VulkanRenderer*>(glfwGetWindowUserPointer(window));
	app->framebufferResized = true;
}

// ==================== CLASS FUNCTIONS ==================== //

int VulkanRenderer::init()
{
	try {
		window.initialize(800, 600, "Test Window");
		window.setFramebufferSizeCallback(this, framebufferResizeCallback);
		createInstance();
		setupDebugMessenger();
		createSurface();
		getPhysicalDevice();
		createLogicalDevice();
		createSwapChain();
		createImageViews();
		createRenderPass();
		createGraphicsPipeline();
		createFramebuffers();
		createCommandPool();
		createCommandBuffers();
		createSyncObjects();


		return EXIT_SUCCESS;
	}
	catch (const std::runtime_error& e) {
		std::cout << e.what() << std::endl;
		return EXIT_FAILURE;
	}
}

void VulkanRenderer::drawFrame()
{
	vkWaitForFences(mainDevice.logicalDevice, 1, &inFlightFences[currentFrame], VK_TRUE, UINT64_MAX);

	uint32_t imageIndex;
	VkResult result = vkAcquireNextImageKHR(
		mainDevice.logicalDevice,
		swapchain,
		UINT64_MAX,
		acquireSemaphores[currentFrame],
		VK_NULL_HANDLE,
		&imageIndex
	);

	if (result == VK_ERROR_OUT_OF_DATE_KHR) {
		recreateSwapchain();
		return;
	} else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
		throw std::runtime_error("Failed to acquire swap chain image");
	}

	vkResetFences(mainDevice.logicalDevice, 1, &inFlightFences[currentFrame]); // Reset if we end up submitting commands

	vkResetCommandBuffer(commandBuffers[currentFrame], 0);
	recordCommandBuffer(commandBuffers[currentFrame], imageIndex);

	VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };

	VkSubmitInfo submitInfo{
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &acquireSemaphores[currentFrame],
		.pWaitDstStageMask = waitStages,
		.commandBufferCount = 1,
		.pCommandBuffers = &commandBuffers[currentFrame],
		.signalSemaphoreCount = 1,
		.pSignalSemaphores = &submitSemaphores[imageIndex],
	};

	if (vkQueueSubmit(queues.graphicsQueue, 1, &submitInfo, inFlightFences[currentFrame]) != VK_SUCCESS) {
		throw std::runtime_error("Failed to submit draw command buffer");
	}

	VkPresentInfoKHR presentInfo{
		.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &submitSemaphores[imageIndex],
		.swapchainCount = 1,
		.pSwapchains = &swapchain,
		.pImageIndices = &imageIndex,
		.pResults = nullptr, // Optional
	};
	
	result = vkQueuePresentKHR(queues.presentationQueue, &presentInfo);
	if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || framebufferResized == true) {
		framebufferResized = false;
		recreateSwapchain();
	}
	else if (result != VK_SUCCESS) {
		throw std::runtime_error("Failed to present swap chain image");
	}

	currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void VulkanRenderer::createInstance()
{
	// ================== CHECK FOR SUPPORT ================== //
	if (enableValidationLayers && !checkValidationLayerSupport()) {
		throw std::runtime_error("Some required validation layer(s) are not supported");
	}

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

	// We can use this to create the debug messenger that will capture instance 
	VkDebugUtilsMessengerCreateInfoEXT debugMessengerCreateInfo{};
	if (enableValidationLayers) {
		populateDebugMessengerCreateInfo(debugMessengerCreateInfo);
		createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT*) &debugMessengerCreateInfo;
	}
	else {
		createInfo.pNext = nullptr;
	}

	createInfo.flags = 0;
	createInfo.pApplicationInfo = &appInfo;

	// Setup the validation layers
	if (enableValidationLayers) {
		createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
		createInfo.ppEnabledLayerNames = validationLayers.data();
	}
	else {
		createInfo.enabledLayerCount = 0;
		createInfo.ppEnabledLayerNames = nullptr;
	}
	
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

	if (enableValidationLayers) 
	{
		instanceExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	}

	if (!checkInstanceExtensionSupported(instanceExtensions))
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

	queueFamilyIndices = getQueueFamilies(mainDevice.physicalDevice);
	std::unordered_set<int> uniqueQueueFamilyIndices = { 
		queueFamilyIndices.graphicsFamily, queueFamilyIndices.presentationFamily 
	};

	// Create the Queue Create Infos for the queues are we using
	std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;

	float priority = 1.0f;
	for (int queueFamilyIndex: uniqueQueueFamilyIndices) {
		VkDeviceQueueCreateInfo queueCreateInfo{};
		queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueCreateInfo.pNext = nullptr;
		queueCreateInfo.flags = 0;
	
		queueCreateInfo.queueFamilyIndex = static_cast<uint32_t>(queueFamilyIndex);
		queueCreateInfo.queueCount = 1;
		queueCreateInfo.pQueuePriorities = &priority;
		
		queueCreateInfos.push_back(queueCreateInfo);
	}

	VkDeviceCreateInfo createInfo{};

	createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	createInfo.pNext = nullptr;
	createInfo.flags = 0;
	
	// Queues the logical device needs to create and the information to do so
	// We are only using one queue at the moment.
	createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());

	// Loop over the queues we are using and add the info
	createInfo.pQueueCreateInfos = queueCreateInfos.data();

	// Back to createInfo
	createInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
	createInfo.ppEnabledExtensionNames = deviceExtensions.data();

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

	vkGetDeviceQueue(mainDevice.logicalDevice, queueFamilyIndices.graphicsFamily, 0, &(queues.graphicsQueue));
	vkGetDeviceQueue(mainDevice.logicalDevice, queueFamilyIndices.presentationFamily, 0, &(queues.presentationQueue));
}

void VulkanRenderer::createSurface()
{
	window.createSurface(instance, &surface);
}

void VulkanRenderer::createSwapChain()
{
	SwapChainDetails details = getSwapChainDetails(mainDevice.physicalDevice);

	// CHOOSE BEST SURFACE FORMAT
	VkSurfaceFormatKHR surfaceFormat = chooseBestSurfaceFormat(details.surfaceFormats);

	// CHOOSE BEST PRESENTATION MODE
	VkPresentModeKHR presentationMode = chooseBestPresentationMode(details.presentationModes);

	// CHOOSE SWAP CHAIN IMAGE RESOLUTION
	VkExtent2D imageExtent = chooseImageResolution(details.surfaceCapabilities);

	VkSwapchainCreateInfoKHR swapchainCreateInfo{
		.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
		.pNext = nullptr,
		.flags = 0,
		.surface = surface,
		.minImageCount = details.surfaceCapabilities.minImageCount + 1,
		.imageFormat = surfaceFormat.format,
		.imageColorSpace = surfaceFormat.colorSpace,
		.imageExtent = imageExtent,
		.imageArrayLayers = 1,
		.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
		.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
		.queueFamilyIndexCount = 0,
		.pQueueFamilyIndices = nullptr,
		.preTransform = details.surfaceCapabilities.currentTransform,
		.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
		.presentMode = presentationMode,
		.clipped = VK_TRUE,
		.oldSwapchain = VK_NULL_HANDLE
	};
	
	// Ensure there are sufficient images available
	if (details.surfaceCapabilities.maxImageCount > 0 && swapchainCreateInfo.minImageCount > details.surfaceCapabilities.maxImageCount) {
		swapchainCreateInfo.minImageCount = details.surfaceCapabilities.maxImageCount;
	}

	// Fill in the queue families
	std::vector<uint32_t> uniqueQueueFamilyIndices = 
	{ 
		static_cast<uint32_t>(queueFamilyIndices.graphicsFamily), 
		static_cast<uint32_t>(queueFamilyIndices.presentationFamily)
	};

	if (queues.graphicsQueue != queues.presentationQueue) {
		swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
		swapchainCreateInfo.queueFamilyIndexCount = 2;
		swapchainCreateInfo.pQueueFamilyIndices = uniqueQueueFamilyIndices.data();
	}
	else {
		swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		swapchainCreateInfo.queueFamilyIndexCount = 0; // Optional
		swapchainCreateInfo.pQueueFamilyIndices = nullptr; // Optional
	}

	if (vkCreateSwapchainKHR(mainDevice.logicalDevice, &swapchainCreateInfo, nullptr, &swapchain) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create swap chain");
	}

	// The image count may be higher since we gave a minimum
	uint32_t imageCount{ 0 };
	vkGetSwapchainImagesKHR(mainDevice.logicalDevice, swapchain, &imageCount, nullptr);
	swapchainImages.resize(imageCount);
	vkGetSwapchainImagesKHR(mainDevice.logicalDevice, swapchain, &imageCount, swapchainImages.data());

	swapchainFormat = surfaceFormat.format;
	swapchainExtent = imageExtent;
}

void VulkanRenderer::createImageViews()
{
	swapchainImageViews.resize(swapchainImages.size());

	for (size_t i = 0; i < swapchainImages.size(); i++) {
		VkImageViewCreateInfo createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		createInfo.pNext = nullptr;
		createInfo.flags = 0;
		createInfo.image = swapchainImages[i];
		createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		createInfo.format = swapchainFormat;
		createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
		createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
		createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
		createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
		createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		createInfo.subresourceRange.baseMipLevel = 0;
		createInfo.subresourceRange.levelCount = 1;
		createInfo.subresourceRange.baseArrayLayer = 0;
		createInfo.subresourceRange.layerCount = 1;
		if (vkCreateImageView(mainDevice.logicalDevice, &createInfo, nullptr, &swapchainImageViews[i]) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create image views");
		}
	}
}

void VulkanRenderer::createGraphicsPipeline()
{
	VkGraphicsPipelineCreateInfo pipelineCreateInfo{};

	pipelineCreateInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	pipelineCreateInfo.pNext = nullptr;
	pipelineCreateInfo.flags = 0;
	pipelineCreateInfo.stageCount = 2;

	// Shaders
	auto vertexShaderBin = readFile("vert.spv");
	auto fragmentShaderBin = readFile("frag.spv");

	auto vertexShader = createShaderModule(vertexShaderBin);
	auto fragmentShader = createShaderModule(fragmentShaderBin);

	VkPipelineShaderStageCreateInfo vertexShaderStageCreateInfo{};
	vertexShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	vertexShaderStageCreateInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
	vertexShaderStageCreateInfo.module = vertexShader;
	vertexShaderStageCreateInfo.pName = "main"; // The function to call
	vertexShaderStageCreateInfo.pSpecializationInfo = nullptr;

	VkPipelineShaderStageCreateInfo fragmentShaderStageCreateInfo{};
	fragmentShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	fragmentShaderStageCreateInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	fragmentShaderStageCreateInfo.module = fragmentShader;
	fragmentShaderStageCreateInfo.pName = "main"; // The function to call
	fragmentShaderStageCreateInfo.pSpecializationInfo = nullptr;

	VkPipelineShaderStageCreateInfo shaderStages[] = { vertexShaderStageCreateInfo, fragmentShaderStageCreateInfo };

	pipelineCreateInfo.pStages = shaderStages;


	// Vertex Input
	VkPipelineVertexInputStateCreateInfo pipelineVertexInputStateCreateInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.vertexBindingDescriptionCount = 0,
		.pVertexBindingDescriptions = nullptr,
		.vertexAttributeDescriptionCount = 0,
		.pVertexAttributeDescriptions = nullptr,
	};

	// For now, there are no vertices since we hard coded it into the shader.

	pipelineCreateInfo.pVertexInputState = &pipelineVertexInputStateCreateInfo;


	// Primitive assembly
	VkPipelineInputAssemblyStateCreateInfo inputAssemblyStateCreateInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
		.primitiveRestartEnable = VK_FALSE
	};
	pipelineCreateInfo.pInputAssemblyState = &inputAssemblyStateCreateInfo;

	pipelineCreateInfo.pTessellationState = nullptr; // No tessellation for now

	
	VkViewport viewport{};
	viewport.x = 0.0f;
	viewport.y = 0.0f;
	viewport.width = (float)swapchainExtent.width;
	viewport.height = (float)swapchainExtent.height;
	viewport.minDepth = 0.0f;
	viewport.maxDepth = 1.0f;

	VkRect2D scissor{};
	scissor.offset = { 0, 0 };
	scissor.extent = swapchainExtent;

	VkPipelineViewportStateCreateInfo viewportStateCreateInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = 1,
		.pViewports = &viewport,
		.scissorCount = 1,
		.pScissors = &scissor,
	};

	pipelineCreateInfo.pViewportState = &viewportStateCreateInfo;

	// Rasterization
	VkPipelineRasterizationStateCreateInfo rasterizer{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.depthClampEnable = VK_FALSE,
		.rasterizerDiscardEnable = VK_FALSE,
		.polygonMode = VK_POLYGON_MODE_FILL,
		.cullMode = VK_CULL_MODE_BACK_BIT,
		.frontFace = VK_FRONT_FACE_CLOCKWISE,
		.depthBiasEnable = VK_FALSE,
		.depthBiasConstantFactor = 0.0f,
		.depthBiasClamp = 0.0f,
		.depthBiasSlopeFactor = 0.0f,
		.lineWidth = 1.0f,
	};

	pipelineCreateInfo.pRasterizationState = &rasterizer;

	// Multisampling
	VkPipelineMultisampleStateCreateInfo multisampling{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
		.sampleShadingEnable = VK_FALSE,
		.minSampleShading = 1.0f,
		.pSampleMask = nullptr,
		.alphaToCoverageEnable = VK_FALSE,
		.alphaToOneEnable = VK_FALSE,
	};
	
	pipelineCreateInfo.pMultisampleState = &multisampling;

	// Depth and stencil testing
	// Apparently we don't do this for now. Depth testing is to settle which object is in front and stencil testing is if you have a stencil you want to fill in

	pipelineCreateInfo.pDepthStencilState = nullptr;

	VkPipelineColorBlendAttachmentState colorBlendAttachment{
		.blendEnable = VK_FALSE,
		.srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
		.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO,
		.colorBlendOp = VK_BLEND_OP_ADD,
		.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
		.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
		.alphaBlendOp = VK_BLEND_OP_ADD,
		.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
	};


	VkPipelineColorBlendStateCreateInfo colorBlending{};
	colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	colorBlending.logicOpEnable = VK_FALSE;
	colorBlending.logicOp = VK_LOGIC_OP_COPY; // Optional
	colorBlending.attachmentCount = 1;
	colorBlending.pAttachments = &colorBlendAttachment;
	colorBlending.blendConstants[0] = 0.0f; // Optional
	colorBlending.blendConstants[1] = 0.0f; // Optional
	colorBlending.blendConstants[2] = 0.0f; // Optional
	colorBlending.blendConstants[3] = 0.0f; // Optional
	
	pipelineCreateInfo.pColorBlendState = &colorBlending;
	
	// Dynamic State
	std::vector<VkDynamicState> dynamicStates = {
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR
	};

	VkPipelineDynamicStateCreateInfo pipelineDynamicStateCreateInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.pNext = nullptr,
		.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
		.pDynamicStates = dynamicStates.data()
	};

	pipelineCreateInfo.pDynamicState = &pipelineDynamicStateCreateInfo;

	VkPushConstantRange pushConstantRange{
		.stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
		.offset = 0,
		.size = sizeof(float),
	};

	VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = 0,
		.pSetLayouts = nullptr,
		.pushConstantRangeCount = 1,
		.pPushConstantRanges = &pushConstantRange,
	};

	if (vkCreatePipelineLayout(mainDevice.logicalDevice, &pipelineLayoutCreateInfo, nullptr, &pipelineLayout) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create pipeline layout");
	}
	
	pipelineCreateInfo.layout = pipelineLayout;
	pipelineCreateInfo.renderPass = renderPass;
	pipelineCreateInfo.subpass = 0; // Index of subpass

	pipelineCreateInfo.basePipelineHandle = VK_NULL_HANDLE; // Optional Either give it the handle of the pipeline
	pipelineCreateInfo.basePipelineIndex = -1; // Optional or reference it by it's index

	if (vkCreateGraphicsPipelines(mainDevice.logicalDevice, VK_NULL_HANDLE, 1, &pipelineCreateInfo, nullptr, &graphicsPipeline) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create graphics pipeline");
	}

	vkDestroyShaderModule(mainDevice.logicalDevice, vertexShader, nullptr);
	vkDestroyShaderModule(mainDevice.logicalDevice, fragmentShader, nullptr);
}

VkShaderModule VulkanRenderer::createShaderModule(const std::vector<char>& code)
{
	VkShaderModuleCreateInfo createInfo{};

	createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	createInfo.pNext = nullptr;
	createInfo.flags = 0;
	createInfo.codeSize = code.size();
	createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

	VkShaderModule shaderModule;
	vkCreateShaderModule(mainDevice.logicalDevice, &createInfo, nullptr, &shaderModule);

	return shaderModule;
}

void VulkanRenderer::createRenderPass()
{
	VkAttachmentDescription colorAttachment{
		.format = swapchainFormat,
		.samples = VK_SAMPLE_COUNT_1_BIT,
		.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
		.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
		.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
		.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, // dont care
		.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR // ready for presentation
	};

	VkAttachmentReference colorAttachmentRef{
		.attachment = 0,
		.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
	};

	VkSubpassDescription subpass{
		.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
		.colorAttachmentCount = 1,
		.pColorAttachments = &colorAttachmentRef
	};

	VkSubpassDependency dependency{
		.srcSubpass = VK_SUBPASS_EXTERNAL,
		.dstSubpass = 0,
		.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
		.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
		.srcAccessMask = 0,
		.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
		.dependencyFlags = 0
	};

	VkRenderPassCreateInfo renderPassInfo{
		.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
		.attachmentCount = 1,
		.pAttachments = &colorAttachment,
		.subpassCount = 1,
		.pSubpasses = &subpass,
		.dependencyCount = 1,
		.pDependencies = &dependency,
	};

	if (vkCreateRenderPass(mainDevice.logicalDevice, &renderPassInfo, nullptr, &renderPass) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create render pass");
	}
}

void VulkanRenderer::createFramebuffers()
{
	// Apparently we need one frambuffer per imageview
	swapchainFramebuffers.resize(swapchainImageViews.size());

	for (size_t i = 0; i < swapchainImageViews.size(); i++) {
		VkImageView attachments[] = {
			swapchainImageViews[i]
		};
		VkFramebufferCreateInfo framebufferInfo{
			.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
			.renderPass = renderPass,
			.attachmentCount = 1,
			.pAttachments = attachments,
			.width = swapchainExtent.width,
			.height = swapchainExtent.height,
			.layers = 1
		};
		if (vkCreateFramebuffer(mainDevice.logicalDevice, &framebufferInfo, nullptr, &swapchainFramebuffers[i]) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create framebuffer");
		}
	}
}

void VulkanRenderer::createCommandPool()
{
	VkCommandPoolCreateInfo poolCreateInfo{
		.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
		.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
		.queueFamilyIndex = static_cast<uint32_t>(queueFamilyIndices.graphicsFamily)
	};
	if (vkCreateCommandPool(mainDevice.logicalDevice, &poolCreateInfo, nullptr, &commandPool) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create command pool");
	}
}

void VulkanRenderer::createCommandBuffers()
{
	commandBuffers.resize(MAX_FRAMES_IN_FLIGHT);

	VkCommandBufferAllocateInfo allocateInfo{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.commandPool = commandPool,
		.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
		.commandBufferCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT)
	};

	if (vkAllocateCommandBuffers(mainDevice.logicalDevice, &allocateInfo, commandBuffers.data()) != VK_SUCCESS) {
		throw std::runtime_error("Failed to allocate command buffer");
	}
}

void VulkanRenderer::createSyncObjects()
{
	VkSemaphoreCreateInfo semaphoreInfo{
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
	};

	VkFenceCreateInfo fenceInfo{
		.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
		.flags = VK_FENCE_CREATE_SIGNALED_BIT
	};

	acquireSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
	submitSemaphores.resize(swapchainImageViews.size());
	inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

	for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
		if (vkCreateSemaphore(mainDevice.logicalDevice, &semaphoreInfo, nullptr, &acquireSemaphores[i]) != VK_SUCCESS ||
			vkCreateFence(mainDevice.logicalDevice, &fenceInfo, nullptr, &inFlightFences[i]) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create synchronization objects for a frame");
		}
	}
	for (int i = 0; i < swapchainImageViews.size(); i++) {
		if (vkCreateSemaphore(mainDevice.logicalDevice, &semaphoreInfo, nullptr, &submitSemaphores[i]) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create synchronization objects for a frame");
		}
	}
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

		VkBool32 presentationSupport;
		vkGetPhysicalDeviceSurfaceSupportKHR(device, index, surface, &presentationSupport);
		if (queueFamilyProperty.queueCount > 0
			&& presentationSupport
			&& queueFamilyIndices.presentationFamily == -1) 
		{
			queueFamilyIndices.presentationFamily = index;
		}

		if (queueFamilyIndices.isValid()) {
			break;
		}

		index++;
	}

	return queueFamilyIndices;
}

SwapChainDetails VulkanRenderer::getSwapChainDetails(VkPhysicalDevice device)
{
	SwapChainDetails details{};

	vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &(details.surfaceCapabilities));

	uint32_t surfaceFormatCount = 0;
	vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &surfaceFormatCount, nullptr);
	if (surfaceFormatCount != 0) {
		details.surfaceFormats.resize(surfaceFormatCount);
		vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &surfaceFormatCount, details.surfaceFormats.data());
	}

	uint32_t presentationModeCount = 0;
	vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentationModeCount, nullptr);
	if (presentationModeCount != 0) {
		details.presentationModes.resize(presentationModeCount);
		vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentationModeCount, details.presentationModes.data());
	}

	return details;
}

bool VulkanRenderer::checkValidationLayerSupport()
{
	uint32_t layerCount;
	vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

	std::vector<VkLayerProperties> availableLayers(layerCount);
	vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

	for (auto &neededLayer : validationLayers) {
		bool layerFound = false;
		for (auto &availableLayer : availableLayers) {
			if (strcmp(neededLayer, availableLayer.layerName) == 0) {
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

void VulkanRenderer::setupDebugMessenger()
{
	if (!enableValidationLayers) {
		return;
	}

	VkDebugUtilsMessengerCreateInfoEXT createInfo{};
	populateDebugMessengerCreateInfo(createInfo);

	VkResult res = CreateDebugUtilsMessengerEXT(instance, &createInfo, nullptr, &debugMessenger);

	if (res != VK_SUCCESS) {
		throw std::runtime_error("Failed to create debug messenger");
	}
}

bool VulkanRenderer::checkInstanceExtensionSupported(std::vector<const char*> &checkExtensions)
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
	for (const auto& checkExtension : checkExtensions) 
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

bool VulkanRenderer::checkDeviceExtensionSupported(VkPhysicalDevice device, const std::vector<const char*> &requiredExtensions)
{
	uint32_t extensionCount;
	vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

	if (extensionCount == 0) {
		return false;
	}

	std::vector<VkExtensionProperties> extensions(extensionCount);
	vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, extensions.data());

	for (const auto& requiredExtension : requiredExtensions) {
		bool hasExtension = false;
		for (const auto& deviceExtension : extensions) {
			if (strcmp(deviceExtension.extensionName, requiredExtension) == 0) {
				hasExtension = true;
				break;
			}
		}
		if (!hasExtension) {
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

	bool extensionsSupported = checkDeviceExtensionSupported(device, deviceExtensions);

	SwapChainDetails swapChainDetails = getSwapChainDetails(device);
	bool swapChainValid = !swapChainDetails.presentationModes.empty() && !swapChainDetails.surfaceFormats.empty();

	return queueFamilyIndices.isValid() && extensionsSupported && swapChainValid;
}

void VulkanRenderer::cleanup()
{
	vkDeviceWaitIdle(mainDevice.logicalDevice);

	for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
		vkDestroySemaphore(mainDevice.logicalDevice, acquireSemaphores[i], nullptr);
		vkDestroyFence(mainDevice.logicalDevice, inFlightFences[i], nullptr);
	}
	for (size_t i = 0; i < swapchainImageViews.size(); i++) {
		vkDestroySemaphore(mainDevice.logicalDevice, submitSemaphores[i], nullptr);
	}
	vkDestroyCommandPool(mainDevice.logicalDevice, commandPool, nullptr);
	vkDestroyPipeline(mainDevice.logicalDevice, graphicsPipeline, nullptr);
	vkDestroyPipelineLayout(mainDevice.logicalDevice, pipelineLayout, nullptr);
	vkDestroyRenderPass(mainDevice.logicalDevice, renderPass, nullptr);
	cleanupSwapchain();
	vkDestroySurfaceKHR(instance, surface, nullptr);
	DestroyDebugUtilsMessengerEXT(instance, debugMessenger, nullptr);
	vkDestroyDevice(mainDevice.logicalDevice, nullptr);
	vkDestroyInstance(instance, nullptr);
}

VkSurfaceFormatKHR VulkanRenderer::chooseBestSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats)
{
	if (formats.size() == 1 && formats[0].format == VK_FORMAT_UNDEFINED)
	{
		// All formats are available, so we can choose any format
		return { VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };
	}

	for (const auto &format : formats)
	{
		if ((format.format == VK_FORMAT_R8G8B8A8_UNORM || format.format == VK_FORMAT_B8G8R8A8_UNORM)
			&& format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
		{
			return format;
		}
	}

	return formats[0];
}

VkPresentModeKHR VulkanRenderer::chooseBestPresentationMode(const std::vector<VkPresentModeKHR>& presentationModes)
{
	for (const auto &presentationMode : presentationModes)
	{
		if (presentationMode ==  VK_PRESENT_MODE_MAILBOX_KHR)
		{
			return presentationMode;
		}
	}
	// Vulkan Specs says this has to be available
	return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D VulkanRenderer::chooseImageResolution(const VkSurfaceCapabilitiesKHR& surfaceCapabilities)
{
	if (surfaceCapabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) 
	{
		return surfaceCapabilities.currentExtent;
	}
	else 
	{
		int width, height;
		window.getFramebufferSize(&width, &height);

		VkExtent2D actualExtent = { 800, 600 };
		actualExtent.width = std::max(surfaceCapabilities.minImageExtent.width,
			std::min(surfaceCapabilities.maxImageExtent.width, actualExtent.width));
		actualExtent.height = std::max(surfaceCapabilities.minImageExtent.height,
			std::min(surfaceCapabilities.maxImageExtent.height, actualExtent.height));
		return actualExtent;
	}
}

void VulkanRenderer::recordCommandBuffer(VkCommandBuffer buffer, uint32_t imageIndex)
{
	VkCommandBufferBeginInfo beginInfo{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = 0,
		.pInheritanceInfo = nullptr
	};
	if (vkBeginCommandBuffer(buffer, &beginInfo) != VK_SUCCESS) {
		throw std::runtime_error("Failed to begin recording command buffer");
	}

	// Add push constants
	float uTime = (float) glfwGetTime();
	vkCmdPushConstants(buffer, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(float), &uTime);

	VkClearValue clearColor = { {0.8f, 1.0f, 0.8f, 1.0f} };

	VkRenderPassBeginInfo renderPassInfo{
		.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
		.renderPass = renderPass,
		.framebuffer = swapchainFramebuffers[imageIndex],
		.renderArea = {
			.offset = { 0, 0 },
			.extent = swapchainExtent
		},
		.clearValueCount = 1,
		.pClearValues = &clearColor
	};
	
	vkCmdBeginRenderPass(buffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

	vkCmdBindPipeline(buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);

	VkViewport viewport{};
	viewport.x = 0.0f;
	viewport.y = 0.0f;
	viewport.width = static_cast<float>(swapchainExtent.width);
	viewport.height = static_cast<float>(swapchainExtent.height);
	viewport.minDepth = 0.0f;
	viewport.maxDepth = 1.0f;
	vkCmdSetViewport(buffer, 0, 1, &viewport);

	VkRect2D scissor{};
	scissor.offset = { 0, 0 };
	scissor.extent = swapchainExtent;
	vkCmdSetScissor(buffer, 0, 1, &scissor);

	vkCmdDraw(buffer, 3, 1, 0, 0);

	vkCmdEndRenderPass(buffer);

	if (vkEndCommandBuffer(buffer) != VK_SUCCESS) {
		throw std::runtime_error("Failed to record command buffer");
	}

}

void VulkanRenderer::cleanupSwapchain() {
	for (auto framebuffer : swapchainFramebuffers) {
		vkDestroyFramebuffer(mainDevice.logicalDevice, framebuffer, nullptr);
	}

	for (auto imageView : swapchainImageViews) {
		vkDestroyImageView(mainDevice.logicalDevice, imageView, nullptr);
	}

	vkDestroySwapchainKHR(mainDevice.logicalDevice, swapchain, nullptr);
}

void VulkanRenderer::recreateSwapchain()
{
	int windowWidth = 0, windowHeight = 0;
	window.getFramebufferSize(&windowWidth, &windowHeight);
	while (windowWidth == 0 || windowHeight == 0) {
		window.getFramebufferSize(&windowWidth, &windowHeight);
		glfwWaitEvents();
	}

	vkDeviceWaitIdle(mainDevice.logicalDevice);
	
	cleanupSwapchain();

	createSwapChain();
	createImageViews();
	createFramebuffers();
}

VkResult VulkanRenderer::CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pMessenger)
{
	auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
	
	if (func == nullptr) {
		return VK_ERROR_EXTENSION_NOT_PRESENT;
	}

	return func(instance, pCreateInfo, pAllocator, pMessenger);
}

void VulkanRenderer::DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT messenger, const VkAllocationCallbacks* pAllocator)
{
	auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
	if (func == nullptr) {
		return;
	}
	func(instance, messenger, pAllocator);
}

std::vector<char> VulkanRenderer::readFile(const std::string& filename)
{
	std::ifstream file(filename, std::ios::ate | std::ios::binary);
	size_t fsize = (size_t)file.tellg();
	std::vector<char> buffer(fsize);
	file.seekg(0);
	file.read(buffer.data(), fsize);

	return buffer;
}
