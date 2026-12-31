#include <filesystem>
#include <format>
#include <memory>

#include "application/application_window.h"
#include "application/interface.h"

#include "renderer/renderer.h"

#include "renderer/utility/color.h"
#include "renderer/utility/vec3.h"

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

int main()
{	
	const std::string skyboxx = "CoriolisNight4k";

	#ifndef _MSC_VER
		skybox sky("/csl/users/2027jfleming/Desktop/ComputerSystemsLab/RayTracer/assets/skybox.hdr", 3);
	#else
		skybox sky("C:\\Users\\james\\source\\repos\\RayTracer\\RayTracer\\assets\\" + skyboxx + ".hdr", 0.7);
	#endif

	auto settings = std::make_shared<render_settings>();
	settings->aspect_ratio = 16.0 / 9.0;
	settings->set_image_width(600);

	// russian roulette
	settings->max_ray_depth = 50;
	settings->russian_roulette_depth = 5;

	// adaptive sampling
	settings->absolute_tolerance = 0.005;
	settings->relative_tolerance = 0.05;
	settings->min_samples = 200;
	settings->samples_per_convergence_check = 50;

	auto atrous = std::make_shared<atrous_settings>();
	atrous->image_width = settings->get_image_width();
	atrous->image_height = settings->get_image_height();

	atrous->c_phi = 0.05;
	atrous->d_phi = 0.15;
	atrous->n_phi = 0.15;
	atrous->pass_count = 3;
	
	renderer renderer(settings, atrous, &sky);

	std::cout << "Image Width: " << settings->get_image_width() << ", " << "Image Height: " << settings->get_image_height() << '\n';

	std::vector<unsigned char> shared_frame(settings->get_image_width() * settings->get_image_height() * 3);
	std::mutex frame_mutex;
	std::atomic<bool> new_frame_ready{ false };
	std::atomic<bool> keep_rendering{ true };

	// progressive scene state controls
	std::atomic<int> sample_count{ 0 };

	std::thread coordinator_thread([&]() {
		std::vector<unsigned char> local_frame(settings->get_image_width() * settings->get_image_height() * 3);

		while (keep_rendering) {
			if (!settings->running) continue;

			if (settings->reset_accumulation.exchange(false)) {
				renderer.clear_accumulation();
				sample_count = 0;
			}

			if (settings->reset_accumulation.load()) continue;

			sample_count++;

			std::vector<color> hdr = renderer.get_final_render(); // makes a modifiable copy
			renderer.apply_post_processing(hdr, local_frame);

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
			window.update_texture(shared_frame, settings->get_image_width(), settings->get_image_height());
		}

		interface::render(window, settings, atrous);

		window.end_frame();
	}

	keep_rendering = false;
	if (coordinator_thread.joinable()) coordinator_thread.join();

	/*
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
	*/
}