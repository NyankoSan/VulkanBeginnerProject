#pragma once

#include <GLFW/glfw3.h>
#include <string>

class Window
{
private:
	GLFWwindow* window;
public:
	void initialize(int, int, std::string);

	void poll();
};

