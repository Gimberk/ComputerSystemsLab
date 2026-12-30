#pragma once

#include <vector>
#include <glad/glad.h>

#include "../ext/imgui/backends/imgui_impl_glfw.h"

class application_window {
public:
	application_window(int width, int height, const char* title);
	~application_window();

	static void framebuffer_size_callback(GLFWwindow* window, int width, int height);
	//void mouse_callback(GLFWwindow* window, double x_in, double y_in);

	bool should_close() const;

	void begin_frame();
	void end_frame();

	void update_texture(const std::vector<unsigned char>& frame);

	GLFWwindow* get_native_window() const;

private:
	GLFWwindow* window = nullptr;
	GLuint texture = 0;

	bool first_mouse = true;
	float last_x = 0, last_y = 0;
};