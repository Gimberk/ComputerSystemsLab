#pragma once

#include <vector>
#include <glad/glad.h>

#include "../ext/imgui/backends/imgui_impl_glfw.h"

class application_window {
public:
	application_window(int width, int height, const char* title);
	~application_window();

	//void mouse_callback(GLFWwindow* window, double x_in, double y_in);

	bool should_close() const;

	void begin_frame();
	void end_frame();

	void update_texture(const std::vector<unsigned char>& frame, const int width, const int height);

	GLuint get_texture() const { return texture; }

	GLFWwindow* get_native_window() const;

	ImVec2 get_viewport_size() const { return ImVec2(viewport_width, viewport_height); }
private:
	static void framebuffer_size_callback(GLFWwindow* window, int width, int height);

private:
	GLFWwindow* window = nullptr;
	GLuint texture = 0;

	int viewport_width = 0, viewport_height = 0;
};