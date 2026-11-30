#pragma once

#include <memory>
#include <vector>

#include "camera.h"

#include "hittables/primitives/Primitive.h"
#include "hittables/skybox.h"

#include "utility/hit_record.h"
#include "utility/color.h"
#include "utility/vec3.h"

#include "utility/thread_pool.h"

#include "utility/io/file.h"

class world {
public:
	static const color BLACK;
	static const color WHITE;
	static const color RED;
	static const color GREEN;
	static const color BLUE;

	color sun_color;
	vec3 sun_direction;

	int max_ray_depth;

	world(camera* cam) 
		: sun_color(color(254.0 / 255.0, 211.0 / 255.0, 60.0 / 255.0)), sun_direction(vec3(0.707, 0.707, 0)), 
		max_ray_depth(6), cam(cam), sky(nullptr), framebuffer(cam->image_width * cam->image_height * 3) {
		file::load_frame_buffer_progress(&framebuffer);
	}

	world(camera* cam, skybox* sky) 
		: sun_color(color(254.0 / 255.0, 211.0 / 255.0, 60.0 / 255.0)), sun_direction(vec3(0.707, 0.707, 0)), 
		max_ray_depth(6), cam(cam), sky(sky), framebuffer(cam->image_width * cam->image_height * 3) {
		file::load_frame_buffer_progress(&framebuffer);
	}

	world(camera* cam, skybox* sky, int max_ray_depth, color sun_color, vec3 sun_direction)
		: sun_color(sun_color), sun_direction(sun_direction), max_ray_depth(max_ray_depth), cam(cam), sky(sky),
		framebuffer(cam->image_width* cam->image_height * 3) {
		file::load_frame_buffer_progress(&framebuffer);
	}

	void create_object(const std::shared_ptr<primitive>&);

	const std::vector<std::shared_ptr<primitive>>& get_objects() const;

	const hit_record intersect_world(const ray& r) const;

	color ray_color(const ray&, const int = 0, const double = 0.0, const point3& = {}, const bool = false, const bool = false) const;

	const std::vector<unsigned char>* generate_image(thread_pool* pool, bool output = true);

	const double get_time_for_last_frame() const { return time_for_last_frame; }

private:
	void process_pixel_subsection(int start_x, int end_x, int start_y, int end_y);

	double time_for_last_frame = 0;	

	std::vector<std::shared_ptr<primitive>> objects;
	std::vector<std::shared_ptr<primitive>> emissive_objects;

	std::vector<unsigned char> framebuffer;

	camera* cam;
	skybox* sky;

private:
	const bool find_any_hit(const ray& r, double max_t) const;

	// the chance that this light was explicitly chosen
	const double get_light_select_pdf() const { return 1.0 / emissive_objects.size(); }

	const std::shared_ptr<primitive>& sample_random_light_source() const;
};