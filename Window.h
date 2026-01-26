#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <string>
#include <stdexcept>

class Window
{
private:
	GLFWwindow* glfwWindow;
public:
	void initialize(int, int, std::string);

	bool shouldClose() const;

	void cleanup() const;

	void createSurface(const VkInstance&, VkSurfaceKHR*) const;

	void getFramebufferSize(int*, int*) const;

	void setFramebufferSizeCallback(void*, GLFWframebuffersizefun);
};

