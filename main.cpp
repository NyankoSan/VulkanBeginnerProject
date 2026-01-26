#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <stdexcept>
#include <vector>
#include <iostream>

#include "Window.h"
#include "VulkanRenderer.h"

int main()
{
	VulkanRenderer vulkanRenderer;

	if (vulkanRenderer.init() != EXIT_SUCCESS)
	{
		return EXIT_FAILURE;
	}
	
	while (!vulkanRenderer.window.shouldClose())
	{
		glfwPollEvents();
		vulkanRenderer.drawFrame();
	}

	vulkanRenderer.window.cleanup();
	vulkanRenderer.cleanup();

	return 0;
}
