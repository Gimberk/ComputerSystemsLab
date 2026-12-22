#include "settings/world_settings.h"
#include <filesystem>
#include <format>
#include <memory>

#ifdef _MSC_VER
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "ext/imgui/imgui.h"
#include "ext/imgui/imgui_impl_glfw.h"
#include "ext/imgui/imgui_impl_opengl3.h"
#endif

#include "world.h"

#include "utility/color.h"
#include "utility/vec3.h"

#include "utility/thread_pool.h"

#include "hittables/mesh.h"
#include "hittables/primitives/plane.h"
#include "hittables/primitives/sphere.h"

#include "utility/atrous.h"
#include "settings/atrous_settings.h"

#include "utility/model_loader.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "ext/stb_image.h"
#include "ext/stb_image_write.h"

bool first_mouse = true;
float last_x, last_y;

camera cam;

// mouse input is only necessary when compiled on home device
#ifdef _MSC_VER
static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
	glViewport(0, 0, width, height);
}

static void mouse_callback(GLFWwindow* window, double x_in, double y_in) {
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
#endif

int main()
{
	// renderer initialization

	const std::string skyboxx = "CoriolisNight4k";

	#ifndef _MSC_VER
		skybox sky("/csl/users/2027jfleming/Desktop/ComputerSystemsLab/RayTracer/assets/skybox.hdr", 3);
	#else
		skybox sky("C:\\Users\\james\\source\\repos\\RayTracer\\RayTracer\\assets\\" + skyboxx + ".hdr", 0.7);
	#endif

	cam.center = vec3(0.59864, -0.433072, -3.18404);
	cam.pitch = 12.6;
	cam.yaw = -374.8;
	cam.update_camera();

	// scene settings

	world_settings settings;
	settings.max_ray_depth = 32;
	settings.russian_roulette_depth = 3;
	world scene(&cam, &sky, settings);

	atrous_settings atrous;
	atrous.c_phi = 0.25;
	atrous.d_phi = 0.05;
	atrous.n_phi = 0.05;
	atrous.image_width = cam.image_width;
	atrous.image_height = cam.image_height;
	

	thread_pool pool(6);

	// ============================================================
	// ASTRONOMICAL OBSERVATORY — FINAL RENDER SCENE
	// ============================================================
	//
	// Concept:
	//   An ornate brass astronomical instrument displayed on an
	//   open terrace at sunset. Warm and cool lighting contrast
	//   against a coastal twilight environment.
	//
	// IMPORTANT:
	//   - Replace "armillary_sphere.obj" with your downloaded model.
	//   - The model scale and position will probably need adjustment.
	//   - METALLIC comments indicate where to add your metallic values.
	//   - The ceiling and back wall are intentionally omitted so
	//     that the skybox can be seen.
	// ============================================================


	// ------------------------------------------------------------
	// ENVIRONMENT / ARCHITECTURE
	// ------------------------------------------------------------

	// Floor: dark slate, allowing the metallic objects to stand out.
	scene.create_object(std::make_shared<plane>(
		point3(0, -1, -2),
		vec3(0, 1, 0),
		2, 2,
		std::make_unique<material>(
			color(0.16, 0.17, 0.20)
		)
	));

	// Left wall: muted burgundy / warm stone.
	// Provides warm color bleeding and frames the scene.
	scene.create_object(std::make_shared<plane>(
		point3(-1, 0, -2),
		vec3(1, 0, 0),
		2, 2,
		std::make_unique<material>(
			color(0.32, 0.10, 0.075)
		)
	));

	// Right wall: deep blue-green.
	// Provides a cool contrast to the warm lighting.
	scene.create_object(std::make_shared<plane>(
		point3(1, 0, -2),
		vec3(-1, 0, 0),
		2, 2,
		std::make_unique<material>(
			color(0.045, 0.19, 0.22)
		)
	));

	// Intentionally omitted:
	//   - Ceiling
	//   - Back wall
	//
	// The environment map should be visible through the open space.


	// ------------------------------------------------------------
	// CENTRAL OBJECT: ARMILLARY SPHERE / ORRERY
	// ------------------------------------------------------------
	//
	// Download an ornate brass armillary sphere or orrery model.
	// Ideally, it should include:
	//   - Several intersecting metal rings
	//   - A central globe
	//   - A decorative pedestal or base
	//
	// The model below is positioned approximately where the pawn
	// was previously located. Adjust scale and position as needed.
	//
	// METALLIC TARGET: 0.85 - 1.0
	// ------------------------------------------------------------

	// Central armillary sphere
	scene.create_object(std::make_shared<mesh>(
		model_loader::load_model(
			model_loader::get_model_path() + "armillary_sphere.obj",
			vec3(0, -0.13432, -2.15),
			0.5
		),
		std::make_unique<material>(
			color(0.78, 0.48, 0.16), 0.9, 1
		)
	));

	// ------------------------------------------------------------
	// SECONDARY OBJECTS: REFLECTIVE CELESTIAL BODIES
	// ------------------------------------------------------------


	// Blue-silver sphere, positioned right of center.
	// METALLIC TARGET: 0.90 - 1.0
	scene.create_object(std::make_shared<sphere>(
		point3(0.58, -0.70, -2.40),
		0.23,
		std::make_unique<material>(
			color(0.22, 0.38, 0.72), 0.95, 1
		)
	));

	// Smaller turquoise object, closer to the centerpiece.
	// This one should remain mostly diffuse so that the scene
	// has a material contrast rather than being entirely metallic.
	scene.create_object(std::make_shared<sphere>(
		point3(0.02, -0.72, -1.75),
		0.12,
		std::make_unique<material>(
			color(0.06, 0.55, 0.48)
		)
	));


	// ------------------------------------------------------------
	// EMISSIVE LIGHT SOURCES
	// ------------------------------------------------------------

	// Warm light: upper left.
	// Creates golden highlights on the brass and copper.
	scene.create_object(std::make_shared<sphere>(
		point3(-0.55, 0.72, -2.05),
		0.13,
		std::make_unique<material>(
			color(1, 1, 1),
			color(18, 8, 2),
			1
		)
	));

	// Cool light: upper right.
	// Creates blue highlights and balances the warm light.
	scene.create_object(std::make_shared<sphere>(
		point3(0.62, 0.58, -2.55),
		0.11,
		std::make_unique<material>(
			color(1, 1, 1),
			color(2, 7, 17),
			1
		)
	));

	// Small glowing core near the center of the instrument.
	// Adjust its position to sit inside the downloaded model.
	scene.create_object(std::make_shared<sphere>(
		point3(0.0, -0.15, -2.15),
		0.075,
		std::make_unique<material>(
			color(1, 1, 1),
			color(8, 3, 0.5),
			1
		)
	));

	scene.populate_buffers(scene.normals, scene.depths);
	std::cout << "Populated scene normal and depth buffers." << "\n\n";

	std::cout << "Image Width: " << cam.image_width << ", " << "Image Height: " << cam.image_height << '\n';

	// create the window; only run when compiled on home device
	#ifndef _MSC_VER
	if (!glfwInit()) {
		std::cerr << "Failed to initialize GLFW\n";
		return -1;
	}

	// set to opengl 4.6
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(cam.image_width, cam.image_height, "Isn't this where... we came in?", NULL, NULL);
	if (!window) {
		std::cerr << "Failed to create GLFW window\n";
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

	ImGui::StyleColorsDark();

	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 460");

	// init GLAD
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		std::cerr << "Failed to initialize GLAD\n";
		return -1;
	}

	// set up the texture for the Ray Tracer to output to
	GLuint texture;
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, cam.image_width, cam.image_height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);

	GLuint fbo; // framebuffer object
	glGenFramebuffers(1, &fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);

	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, 0); // unbind the fbo

	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwSetCursorPosCallback(window, mouse_callback);

	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();

		// inputs - to be moved later
		if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);

		vec3 directional;

		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) directional += cam.forward_vector();
		if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) directional -= cam.forward_vector();
		if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) directional -= cam.right_vector();
		if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) directional += cam.right_vector();

		if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS) std::cout << cam.center << ' ' << cam.pitch << ' ' << cam.yaw << '\n';

		if (!directional.near_zero()) cam.center += unit_vector(directional) * cam.speed;

		cam.update_camera();

		std::vector<unsigned char>* frame = scene.generate_image(&pool);

		/*
		if (cam.get_accumulation_count() == 50) {
			// run a 5-pass A-Trous denoiser
			for (int pass = 0; pass < 5; pass++) {
				const int step_size = std::pow(2, pass);
				atrous::atrous_pass(step_size, atrous, *frame, scene.normals, scene.depths);
			}

			for (int y = 0; y < cam.image_height; y++) {
				for (int x = 0; x < cam.image_width; x++) {
					const int index = x + (y * cam.image_width);
					const color col(frame->at(index * 3), frame->at(index * 3 + 1), frame->at(index * 3 + 2));

					cam.accumulation[index] = col;
				}
			}

			std::cout << "\nRan A Trous!";
		}
		*/

		// upload the ray tracer data to the texture
		glBindTexture(GL_TEXTURE_2D, texture);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, cam.image_width, cam.image_height,
			GL_RGB, GL_UNSIGNED_BYTE, frame->data());

		const double frame_time = scene.get_time_for_last_frame();

		// configure blit buffers
		glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);

		glClear(GL_COLOR_BUFFER_BIT);

		// blit the pixels to the screen
		glBlitFramebuffer(0, 0, cam.image_width, cam.image_height, 0, cam.image_height, cam.image_width, 0, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();

		ImGui::NewFrame();

		ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
		ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize, ImGuiCond_Always);

		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

		ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar			| 
								 ImGuiWindowFlags_NoResize				| 
								 ImGuiWindowFlags_NoMove				| 
								 ImGuiWindowFlags_NoScrollbar			| 
								 ImGuiWindowFlags_NoSavedSettings		| 
								 ImGuiWindowFlags_NoInputs				|
								 ImGuiWindowFlags_NoBackground;

		const std::string fps = std::format("{:.1f} fps", 1.0 / frame_time);

		if (ImGui::Begin("Overlay", nullptr, flags)) ImGui::Text(fps.c_str());
		ImGui::End();
		
		ImGui::PopStyleColor(2);

		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		glfwSwapBuffers(window);
	}

	glDeleteFramebuffers(1, &fbo);
	glDeleteTextures(1, &texture);
	glfwTerminate();
	#else

	const int accumulation_count = 100;

	double total_time_taken = 0;
	for (int frame_ct = 0; frame_ct < accumulation_count - 1; frame_ct++){
		scene.generate_image(&pool, false);
		total_time_taken += scene.get_time_for_last_frame();

		if (frame_ct % 10 == 0) std::cout << "Accumulation: " << frame_ct << '\n';
	}
	
	std::vector<unsigned char>* frame = scene.generate_image(&pool);

	// run a 5-pass A-Trous denoiser
	for (int pass = 0; pass < 5; pass++) {
		const int step_size = std::pow(2, pass);
		atrous::atrous_pass(step_size, atrous, *frame, scene.normals, scene.depths);
	}

	const int channels = 3;
	const int stride_in_bytes = cam.image_width * channels;

	stbi_write_png("out.png", cam.image_width, cam.image_height, channels, frame->data(), stride_in_bytes);
	std::cout << "\nImage written to " << std::filesystem::current_path() << " in " << total_time_taken << " seconds" << '\n' 
		<< "\t- at " << total_time_taken / accumulation_count << " seconds per frame\n\n";

	//std::cout << "Max Thread Count: " << cam.max_threads << '\n';
	#endif
}