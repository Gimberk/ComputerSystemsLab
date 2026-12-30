#include <filesystem>
#include <format>
#include <memory>

#include "application/application_window.h"
#include "application/interface.h"

#include "renderer/world.h"

#include "renderer/utility/color.h"
#include "renderer/utility/vec3.h"

#include "renderer/settings/atrous_settings.h"
#include "renderer/utility/atrous.h"

#include "renderer/utility/thread_pool.h"

#include "renderer/hittables/mesh.h"
#include "renderer/hittables/primitives/plane.h"
#include "renderer/hittables/primitives/sphere.h"

#include "renderer/utility/model_loader.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "ext/stb_image.h"
#include "ext/stb_image_write.h"

camera cam;

static void apply_post_processing(const atrous_settings& settings, std::vector<color> hdr,
	const std::vector<pixel_statistics>& pixel_stats, std::vector<unsigned char>& framebuffer,
	const std::vector<double>& normals, const std::vector<double>& depths) {
	// a funky lambda to average each pixel's color in the accumulation
	std::transform(hdr.begin(), hdr.end(), pixel_stats.begin(), hdr.begin(),
		[](const color& v, const pixel_statistics& s) {
			return v / s.sample_count;
		});

	// run an N-pass A-Trous denoiser
	for (int pass = 0; pass < settings.pass_count; pass++) {
		const int step_size = std::pow(2, pass);
		//atrous::atrous_pass(step_size, settings, hdr, normals, depths);
	}

	for (int index = 0; index < hdr.size(); index++) {
		color& averaged = hdr[index];

		// tone-map the pixels so they are all in the same format a S-RGB monitor expects them to be.
		averaged = aces_filmic(averaged);

		// apply gamma correction
		const double inv_gamma = 1.0 / 2.2;
		double corrected_x = std::clamp(std::pow(averaged.x, inv_gamma), 0.0, 1.0);
		double corrected_y = std::clamp(std::pow(averaged.y, inv_gamma), 0.0, 1.0);
		double corrected_z = std::clamp(std::pow(averaged.z, inv_gamma), 0.0, 1.0);

		framebuffer[3 * index] = static_cast<unsigned char>(255.999 * corrected_x);
		framebuffer[3 * index + 1] = static_cast<unsigned char>(255.999 * corrected_y);
		framebuffer[3 * index + 2] = static_cast<unsigned char>(255.999 * corrected_z);
	}
}

int main()
{
	// renderer initialization

	const std::string skyboxx = "CoriolisNight4k";

	#ifndef _MSC_VER
		skybox sky("/csl/users/2027jfleming/Desktop/ComputerSystemsLab/RayTracer/assets/skybox.hdr", 3);
	#else
		skybox sky("C:\\Users\\james\\source\\repos\\RayTracer\\RayTracer\\assets\\" + skyboxx + ".hdr", 0.7);
	#endif

	//cam.center = vec3(0.59864, -0.433072, -3.18404);
	//cam.pitch = 12.6;
	//cam.yaw = -374.8;
	cam.center = vec3(0.563264, -0.457538, -3.2588);
	cam.pitch = 10.8;
	cam.yaw = -732;
	cam.update_camera();

	// scene settings

	render_settings settings;

	// russian roulette
	settings.max_ray_depth = 50;
	settings.russian_roulette_depth = 5;

	// adaptive sampling
	settings.absolute_tolerance = 0.005;
	settings.relative_tolerance = 0.05;
	settings.min_samples = 200;
	settings.samples_per_convergence_check = 50;

	world scene(&cam, &sky, settings);

	atrous_settings atrous;
	atrous.image_width = cam.image_width;
	atrous.image_height = cam.image_height;

	atrous.c_phi = 0.05;
	atrous.d_phi = 0.15;
	atrous.n_phi = 0.15;
	atrous.pass_count = 3;
	
	thread_pool pool(std::thread::hardware_concurrency() - 2);

	/*
	// test objs
	scene.create_object(std::make_shared<sphere>(point3(0, 0, 0), 1, std::make_unique<material>(get_null_mat())));

	// sun
	scene.create_object(std::make_shared<sphere>(point3(0, 2.5, 0), 0.4, std::make_unique<material>(get_null_mat(), color(1,1,1), 1)));

	scene.create_object(std::make_shared<plane>(
		point3(0, -1.5, -2),
		vec3(0, 1, 0),
		10, 10,
		std::make_unique<material>(
			color(1,1,1), 1.0, 0.0f, color(1,1,1)
		)
	));
	*/

	// walls / floor

	scene.create_object(std::make_shared<plane>(
		point3(0, -1, -2),
		vec3(0, 1, 0),
		2, 2,
		std::make_unique<material>(
			color(0.16, 0.17, 0.20)
		)
	));

	scene.create_object(std::make_shared<plane>(
		point3(-1, 0, -2),
		vec3(1, 0, 0),
		2, 2,
		std::make_unique<material>(
			color(0.32, 0.10, 0.075)
		)
	));

	scene.create_object(std::make_shared<plane>(
		point3(1, 0, -2),
		vec3(-1, 0, 0),
		2, 2,
		std::make_unique<material>(
			color(0.045, 0.19, 0.22)
		)
	));

	// Central armillary sphere
	scene.create_object(std::make_shared<mesh>(
		model_loader::load_model(
			model_loader::get_model_path() + "armillary_sphere.obj",
			vec3(0, -0.13432, -2.15),
			0.5
		),
		std::make_unique<material>(
			color(0.78, 0.48, 0.16), 1, 0, color(0.78, 0.48, 0.16)
		)
	));

	// lights

	scene.create_object(std::make_shared<sphere>(
		point3(0.58, -0.70, -2.40),
		0.23,
		std::make_unique<material>(
			color(0.22, 0.38, 0.72), 1, 0.25, color(0.22, 0.38, 0.72)
		)
	));

	scene.create_object(std::make_shared<sphere>(
		point3(0.02, -0.72, -1.75),
		0.12,
		std::make_unique<material>(
			color(0.06, 0.55, 0.48)
		)
	));

	scene.create_object(std::make_shared<sphere>(
		point3(-0.55, 0.72, -2.05),
		0.13,
		std::make_unique<material>(
			color(1, 1, 1),
			color(18, 8, 2),
			1
		)
	));

	scene.create_object(std::make_shared<sphere>(
		point3(0.62, 0.58, -2.55),
		0.11,
		std::make_unique<material>(
			color(1, 1, 1),
			color(2, 7, 17),
			1
		)
	));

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

	std::vector<unsigned char> shared_frame(cam.image_width* cam.image_height * 3);
	std::mutex frame_mutex;
	std::atomic<bool> new_frame_ready{ false };
	std::atomic<bool> keep_rendering{ true };

	// progressive scene state controls
	std::atomic<bool> reset_accumulation{ false };
	std::atomic<int> sample_count{ 0 };

	std::thread coordinator_thread([&]() {
		std::vector<unsigned char> local_frame(cam.image_width* cam.image_height * 3);

		while (keep_rendering) {
			if (reset_accumulation.exchange(false)) {
				cam.clear_accumulation();
				sample_count = 0;
			}

			scene.generate_image(&pool, false);

			if (reset_accumulation.load()) continue;

			sample_count++;

			std::vector<color> hdr = cam.get_final_accumulation(); // makes a modifiable copy
			const std::vector<pixel_statistics>& pixel_stats = cam.pixels;
			apply_post_processing(atrous, hdr, pixel_stats, local_frame, scene.normals, scene.depths);

			{
				std::lock_guard<std::mutex> lock(frame_mutex);
				shared_frame.swap(local_frame);
				new_frame_ready = true;
			}
		}
	});

	application_window window(1920, 1080, "Isn't this where... we came in?");

	while (!window.should_close()) {
		window.begin_frame();

		if (new_frame_ready.exchange(false)) {
			std::lock_guard<std::mutex> lock(frame_mutex);
			window.update_texture(shared_frame, cam.image_width, cam.image_height);
		}

		interface::render(window);

		window.end_frame();
	}

	keep_rendering = false;
	if (coordinator_thread.joinable()) coordinator_thread.join();

	// create the window; only run when compiled on home device
	#ifndef _MSC_VER
	const int accumulation_count = 100;

	double total_time_taken = 0;
	for (int frame_ct = 0; frame_ct < accumulation_count - 1; frame_ct++){
		auto start = std::chrono::high_resolution_clock::now();

		scene.generate_image(&pool, false);
		total_time_taken += scene.get_time_for_last_frame();

		if (frame_ct % 10 == 0) {
			auto end = std::chrono::high_resolution_clock::now();
			std::cout << "Accumulation: " << frame_ct << " - in "
				<< std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count() * 1e-9 << " seconds\n";
		}
	}
	
	scene.generate_image(&pool); // outputs to cam's final accumulation

	std::vector<unsigned char> framebuffer(cam.image_width * cam.image_height * 3);
	std::vector<color> hdr = cam.get_final_accumulation(); // makes a modifiable copy
	const std::vector<pixel_statistics>& pixel_stats = scene.read_pixels_statistics(); // reads from an immutable copy

	apply_post_processing(atrous, hdr, pixel_stats, framebuffer, scene.normals, scene.depths);

	const int channels = 3;
	const int stride_in_bytes = cam.image_width * channels;

	stbi_write_png("out.png", cam.image_width, cam.image_height, channels, framebuffer.data(), stride_in_bytes);
	std::cout << "\nImage written to " << std::filesystem::current_path() << " in " << total_time_taken << " seconds" << '\n' 
		<< "\t- at " << total_time_taken / accumulation_count << " seconds per frame\n\n";

	//std::cout << "Max Thread Count: " << cam.max_threads << '\n';
	#endif
}