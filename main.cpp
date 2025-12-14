#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <stdexcept>
#include <vector>
#include <iostream>

#include "Window.h"
#include "VulkanRenderer.h"

int main()
{
	Window window;
	window.initialize(800, 600, "Test Window");
	
	VulkanRenderer vulkanRenderer;

	if (vulkanRenderer.init() != EXIT_SUCCESS)
	{
		return EXIT_FAILURE;
	}
	
	window.poll();

	vulkanRenderer.cleanup();

	return 0;
}