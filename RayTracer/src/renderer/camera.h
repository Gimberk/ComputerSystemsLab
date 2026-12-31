#pragma once

#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>

#include "utility/vec3.h"
#include "utility/color.h"

#include "utility/pixel_statistics.h"

class camera {
public:
	// a bunch of lame camera math stuff
	double focal_length = 1;
	point3 center;

	const int rays_per_pixel = 1;

	unsigned int max_threads = std::max(std::thread::hardware_concurrency(), (unsigned int)5);
	//unsigned int max_threads = (unsigned int)1;

	double pitch = 0, yaw = 0;

	double speed = 0.1;

	double viewport_height;
	double viewport_width;

	vec3 viewport_u, viewport_v;

	vec3 pixel_delta_u;
	vec3 pixel_delta_v;

	vec3 viewport_uppper_left;
	vec3 pixel00_location;

	camera(int image_width, int image_height) : 
		center(vec3(0, 0, 0.5)), accumulation(image_width * image_height), accumulation_count(0), pixels(image_width * image_height),
		image_height(image_height), image_width(image_width) {
		viewport_height = 2;
		viewport_width = viewport_height * (double(image_width) / image_height);

		viewport_u = vec3(viewport_width, 0, 0);
		viewport_v = vec3(0, -viewport_height, 0);

		pixel_delta_u = viewport_u / image_width;
		pixel_delta_v = viewport_v / image_height;

		viewport_uppper_left = center - vec3(0, 0, focal_length) - viewport_u / 2 - viewport_v / 2;
		pixel00_location = viewport_uppper_left + 0.5 * (pixel_delta_u + pixel_delta_v);
	}

	const vec3 forward_vector() const;

	const vec3 right_vector() const;

	void append_accumulation(const int x, const int y, const color col);

	const std::vector<color>& get_final_accumulation() const { return accumulation; }

	void clear_accumulation();

	const std::atomic<int>& get_accumulation_count() const { return accumulation_count; }

	void increment_accumulation_count() { accumulation_count++; }

	void update_camera();

	std::vector<color> accumulation;

	std::vector<pixel_statistics> pixels;

	int image_width;
	int image_height;
private:
	std::atomic<int> accumulation_count;
};