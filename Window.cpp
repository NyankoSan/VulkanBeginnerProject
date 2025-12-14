#include "Window.h"


void Window::initialize(int width, int height, std::string name) {
	glfwInit();

	// This is mandatory when not using OpenGL but Vulkan instead
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

	// This is because resize is a hassle so we will be completely ignoring it
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

	Window::window = glfwCreateWindow(width, height, name.c_str(), nullptr, nullptr);
}

void Window::poll() {
	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();
	}

	glfwDestroyWindow(window);
	glfwTerminate();
}