#include "Window.h"

void Window::initialize(int width, int height, std::string name) {
	glfwInit();

	// This is mandatory when not using OpenGL but Vulkan instead
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

	// This is because resize is a hassle so we will be completely ignoring it
	glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

	Window::glfwWindow = glfwCreateWindow(width, height, name.c_str(), nullptr, nullptr);
}

bool Window::shouldClose() const
{
	return glfwWindowShouldClose(glfwWindow);
}

void Window::cleanup() const {
	glfwDestroyWindow(glfwWindow);
	glfwTerminate();
}

void Window::createSurface(const VkInstance &instance, VkSurfaceKHR *surface) const
{
	VkResult res = glfwCreateWindowSurface(instance, glfwWindow, nullptr, surface);
	if (res != VK_SUCCESS) {
		throw std::runtime_error("Failed to create window surface!");
	}
}

void Window::getFramebufferSize(int* w, int* h) const
{
	glfwGetFramebufferSize(glfwWindow, w, h);
}

void Window::setFramebufferSizeCallback(void* pointer, GLFWframebuffersizefun fn)
{
	glfwSetWindowUserPointer(glfwWindow, pointer);
	glfwSetFramebufferSizeCallback(glfwWindow, fn);
}