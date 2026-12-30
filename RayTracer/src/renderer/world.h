#pragma once

#include <memory>
#include <stdexcept>
#include <vector>

#include "camera.h"

#include "hittables/primitives/Primitive.h"
#include "hittables/skybox.h"

#include "utility/color.h"
#include "utility/hit_record.h"
#include "utility/vec3.h"

#include "utility/pixel_statistics.h"

#include "utility/thread_pool.h"

#include "utility/io/file.h"

#include "settings/render_settings.h"

class world {
public:
	static const color BLACK;
	static const color WHITE;
	static const color RED;
	static const color GREEN;
	static const color BLUE;

	std::vector<double> normals, depths;

public:

	world(camera* cam, render_settings& settings) :
		settings(settings), cam(cam), sky(nullptr), normals(cam->image_width * cam->image_height * 3), 
		depths(cam->image_width * cam->image_height), pixels(cam->image_width * cam->image_height) {
		//file::load_frame_buffer_progress(&framebuffer);

		old_cam_pos = cam->pixel00_location;
		load_settings();
	}

	world(camera* cam, skybox* sky, render_settings& settings) :
		settings(settings), cam(cam), sky(sky), normals(cam->image_width * cam->image_height * 3), 
		depths(cam->image_width * cam->image_height), pixels(cam->image_width * cam->image_height) {
		//file::load_frame_buffer_progress(&framebuffer);

		old_cam_pos = cam->pixel00_location;
		load_settings();
	}

	void create_object(const std::shared_ptr<primitive>&);

	const std::vector<std::shared_ptr<primitive>>& get_objects() const;

	const hit_record intersect_world(const ray& r) const;

	color ray_color(const ray&, const int = 0, const double = 0.0, const point3& = {}, 
		const bool = false, const bool = false, const color& = {1,1,1}) const;

	void generate_image(thread_pool* pool, bool output = true);

	const double get_time_for_last_frame() const { return time_for_last_frame; }

	void populate_buffers(std::vector<double>& normal_out, std::vector<double>& depth_out);

	const std::vector<pixel_statistics>& read_pixels_statistics() const { return pixels; }

private:
	render_settings settings;

	double time_for_last_frame = 0;	

	std::vector<std::shared_ptr<primitive>> objects;
	std::vector<std::shared_ptr<primitive>> emissive_objects;

	camera* cam;
	skybox* sky;

	std::vector<pixel_statistics> pixels;

	vec3 old_cam_pos;

private:
	void process_pixel_subsection(int start_x, int end_x, int start_y, int end_y);

	const bool determine_russian_roulette_compensation(const color& next_throughput, double& rr_compensation) const;

	const bool find_any_hit(const ray& r, double max_t) const;

	const color estimate_direct_lighting(const vec3& wo, const point3& hit_point, const vec3& normal, const material& mat) const;

	const color estimate_indirect_lighting(const vec3& wo, const ray& incoming_ray, const int depth,
		const point3& hit_point, const vec3& normal, const material& mat, const color& throughput) const;

	// the chance that this light was explicitly chosen
	const double get_light_select_pdf() const { return 1.0 / emissive_objects.size(); }

	const std::shared_ptr<primitive>& sample_random_light_source() const;

	void load_settings() {
		if (!settings.is_valid()) throw std::runtime_error("Invalid World Settings.");
	}
};