#include "camera.h"

void camera::append_accumulation(const int x, const int y, const color col) {
	const int index = y * image_width + x;
	accumulation[index] += col;
}

void camera::clear_accumulation() {
	std::fill(accumulation.begin(), accumulation.end(), color());
	accumulation_count = 0;

	pixels.assign(pixels.size(), pixel_statistics{});
}

const vec3 camera::forward_vector() const {
	const double pitch_rad = to_radians(pitch), yaw_rad = to_radians(yaw);
	return vec3(std::cos(pitch_rad) * std::sin(yaw_rad), sin(pitch_rad), cos(pitch_rad) * cos(yaw_rad));
}

const vec3 camera::right_vector() const {
	const double yaw_rad = to_radians(yaw);
	return vec3(std::cos(yaw_rad), 0, -std::sin(yaw_rad));
}

void camera::update_camera()
{
	const vec3 vup(0, 1, 0);

	const vec3 w = -unit_vector(forward_vector());
	const vec3 u = unit_vector(cross(vup, w));
	const vec3 v = cross(w, u);

	const vec3 viewport_u = viewport_width * u;
	const vec3 viewport_v = viewport_height * -v;

	pixel_delta_u = viewport_u / image_width;
	pixel_delta_v = viewport_v / image_height;

	const vec3 viewport_upper_left =
		center
		- w * focal_length
		- viewport_u / 2
		- viewport_v / 2;

	const vec3 new_pixel00_location =
		viewport_upper_left
		+ 0.5 * pixel_delta_u
		+ 0.5 * pixel_delta_v;

	if (new_pixel00_location != pixel00_location)
		clear_accumulation();

	pixel00_location = new_pixel00_location;
}