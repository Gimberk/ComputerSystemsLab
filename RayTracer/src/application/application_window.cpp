#include "application_window.h"

#include <iostream>
#include <algorithm>

#include <GLFW/glfw3.h>

#include "../ext/imgui/imgui.h"
#include "../ext/imgui/backends/imgui_impl_opengl3.h"

application_window::application_window(int width, int height, const char* title) {
	if (!glfwInit()) std::cerr << "Failed to initialize GLFW\n";

	// set to opengl 4.6
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);
	window = glfwCreateWindow(width, height, title, NULL, NULL);
	if (!window) {
		std::cerr << "Failed to create GLFW window\n";
		glfwTerminate();
	}
	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	// init GLAD
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) std::cerr << "Failed to initialize GLAD\n";

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	ImGui::StyleColorsDark();

	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 460");

	// set up the texture for the Ray Tracer to output to
	glCreateTextures(GL_TEXTURE_2D, 1, &texture);
	glTextureParameteri(texture, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTextureParameteri(texture, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTextureStorage2D(texture, 1, GL_RGBA8, 600, 337);
}

application_window::~application_window() {
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	glDeleteTextures(1, &texture);

	glfwDestroyWindow(window);
	glfwTerminate();

	//delete(window);
}

void application_window::framebuffer_size_callback(GLFWwindow* window, int width, int height) {
	glViewport(0, 0, width, height);
}

/*
void application_window::mouse_callback(GLFWwindow* window, double x_in, double y_in) {
	const float x_pos = static_cast<float>(x_in), y_pos = static_cast<float>(y_in);

	if (first_mouse) {
		last_x = x_pos;
		last_y = y_pos;
		first_mouse = false;
	}

	float x_offset = x_pos - last_x;
	float y_offset = y_pos - last_y;
	last_x = x_pos;
	last_y = y_pos;

	const float sensitivity = 0.1f;
	x_offset *= sensitivity;
	y_offset *= sensitivity;

	cam.yaw -= x_offset;
	cam.pitch -= y_offset;

	cam.pitch = std::clamp(cam.pitch, -89.0, 89.0);

	cam.update_camera();
}
*/

bool application_window::should_close() const {
	return glfwWindowShouldClose(window);
}

void application_window::begin_frame() {
	glfwPollEvents();

	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();

	ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());
}

void application_window::end_frame() {
	ImGui::Render();

	int display_w, display_h;

	glfwGetFramebufferSize(window, &display_w, &display_h);

	glViewport(0, 0, display_w, display_h);

	glClearColor(0.1f, 0.1f, 0.1f, 0.1f);
	glClear(GL_COLOR_BUFFER_BIT);

	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

	glfwSwapBuffers(window);
}

void application_window::update_texture(const std::vector<unsigned char>& frame, const int width, const int height) {
	if (width != viewport_width || height != viewport_height) {
		glDeleteTextures(1, &texture);

		glCreateTextures(GL_TEXTURE_2D, 1, &texture);
		glTextureParameteri(texture, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTextureParameteri(texture, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTextureStorage2D(texture, 1, GL_RGBA8, width, height);
	}

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTextureSubImage2D(texture, 0, 0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, frame.data());

	viewport_width = width; viewport_height = height;
}

GLFWwindow* application_window::get_native_window() const {
	return window;
}