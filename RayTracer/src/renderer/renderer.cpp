#include "renderer.h"

#include "hittables/primitives/plane.h"
#include "hittables/mesh.h"
#include "hittables/primitives/sphere.h"

#include "utility/model_loader.h"
#include "utility/color.h"

#include "utility/atrous.h"

renderer::renderer(std::shared_ptr<render_settings> settings, skybox* sky)
	: cam(std::make_unique<camera>(settings->get_image_width(), settings->get_image_height())), 
	settings(settings), pool(std::make_unique<thread_pool>(settings->worker_count)) {
	initialize(sky);
}

void renderer::initialize(skybox* sky) {
	cam = std::make_unique<camera>(settings->get_image_width(), settings->get_image_height());
	scene = sky ? std::make_unique<world>(cam.get(), sky, settings) : std::make_unique<world>(cam.get(), settings);
	pool = std::make_unique<thread_pool>(settings->worker_count);

	cam->center = vec3(0.563264, -0.457538, -3.2588);
	cam->pitch = 10.8;
	cam->yaw = -732;
	cam->update_camera();

	scene->create_object(std::make_shared<plane>(
		point3(0, -1, -2),
		vec3(0, 1, 0),
		2, 2,
		std::make_unique<material>(
			color(0.16, 0.17, 0.20)
		)
	));

	scene->create_object(std::make_shared<plane>(
		point3(-1, 0, -2),
		vec3(1, 0, 0),
		2, 2,
		std::make_unique<material>(
			color(0.32, 0.10, 0.075)
		)
	));

	scene->create_object(std::make_shared<plane>(
		point3(1, 0, -2),
		vec3(-1, 0, 0),
		2, 2,
		std::make_unique<material>(
			color(0.045, 0.19, 0.22)
		)
	));

	// Central armillary sphere
	scene->create_object(std::make_shared<mesh>(
		model_loader::load_model(
			model_loader::get_model_path() + "armillary_sphere.obj",
			vec3(0, -0.13432, -2.15),
			0.5
		),
		std::make_unique<material>(
			color(0.78, 0.48, 0.16), 1, 0, color(0.78, 0.48, 0.16)
		), settings->use_bvh, settings->use_one_layer_bvh
	));

	// lights

	scene->create_object(std::make_shared<sphere>(
		point3(0.58, -0.70, -2.40),
		0.23,
		std::make_unique<material>(
			color(0.22, 0.38, 0.72), 1, 0.25, color(0.22, 0.38, 0.72)
		)
	));

	scene->create_object(std::make_shared<sphere>(
		point3(0.02, -0.72, -1.75),
		0.12,
		std::make_unique<material>(
			color(0.06, 0.55, 0.48)
		)
	));

	scene->create_object(std::make_shared<sphere>(
		point3(-0.55, 0.72, -2.05),
		0.13,
		std::make_unique<material>(
			color(1, 1, 1),
			color(18, 8, 2),
			1
		)
	));

	scene->create_object(std::make_shared<sphere>(
		point3(0.62, 0.58, -2.55),
		0.11,
		std::make_unique<material>(
			color(1, 1, 1),
			color(2, 7, 17),
			1
		)
	));

	scene->create_object(std::make_shared<sphere>(
		point3(0.0, -0.15, -2.15),
		0.075,
		std::make_unique<material>(
			color(1, 1, 1),
			color(8, 3, 0.5),
			1
		)
	));

	scene->populate_buffers(scene->normals, scene->depths);
}

void renderer::clear_accumulation() {
	initialize(scene->get_skybox_ptr());
}

const std::vector<color>& renderer::get_final_render() {
	scene->generate_image(pool.get());
	return cam->get_final_accumulation();
}

void renderer::apply_post_processing(std::vector<color> hdr, std::vector<unsigned char>& framebuffer) const {
	// a funky lambda to average each pixel's color in the accumulation
	std::transform(hdr.begin(), hdr.end(), cam->pixels.begin(), hdr.begin(),
		[](const color& v, const pixel_statistics& s) {
			return v / s.sample_count;
		});

	// run an N-pass A-Trous denoiser
	if (settings->denoising_enabled) {
		for (int pass = 0; pass < settings->atrous_pass_count; pass++) {
			const int step_size = std::pow(2, pass);
			atrous::atrous_pass(step_size, settings, hdr, scene->normals, scene->depths);
		}
	}

	// use EV Stops scaling
	const double exposure_scale = std::pow(2.0, settings->exposure);

	for (int index = 0; index < hdr.size(); index++) {
		color& averaged = hdr[index];

		averaged *= exposure_scale;

		// tone-map the pixels so they are all in the same format a S-RGB monitor expects them to be.
		if (settings->tone_mapping) averaged = aces_filmic(averaged);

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