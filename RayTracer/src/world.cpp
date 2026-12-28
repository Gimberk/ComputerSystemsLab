#include "world.h"

#include "hittables/primitives/Primitive.h"

#include "utility/math.h"

#include "materials/cook_torrance.h"

#include <algorithm>
#include <chrono>
#include <future>
#include <iomanip>
#include <limits>
#include <memory>

const color world::BLACK(0, 0, 0);
const color world::WHITE(1, 1, 1);
const color world::RED(1, 0, 0);
const color world::GREEN(0, 1, 0);
const color world::BLUE(0, 0, 1);

constexpr double epsilon = 1e-5;

const std::shared_ptr<primitive>& world::sample_random_light_source() const {
	static const std::shared_ptr<primitive> null_ptr;

	if (emissive_objects.empty()) return null_ptr;
	return emissive_objects[utility::random_integer_bounds(0, emissive_objects.size() - 1)];
}

void world::create_object(const std::shared_ptr<primitive>& obj) {
	objects.emplace_back(obj);

	if (!obj->has_material()) {
		std::cerr << "Object not created; lacking material!" << '\n';
		return;
	}

	if (obj->get_material()->emission_intensity > epsilon) emissive_objects.emplace_back(obj);
}

const bool world::find_any_hit(const ray& r, double max_t) const {
	for (const auto& obj : objects) {
		if (obj->type == primitive_type::triangle) continue;

		const hit_record hit = obj->intersect(r);
		if (hit.valid && hit.t > epsilon && hit.t < max_t) return true;
	}

	return false;
}

const std::vector<std::shared_ptr<primitive>>& world::get_objects() const { return objects; }

const hit_record world::intersect_world(const ray& r) const {
	double closest_so_far = std::numeric_limits<double>::infinity();
	const primitive* closest_obj = nullptr;

	for (const std::shared_ptr<primitive>& obj : get_objects()) {
		if (obj->type == primitive_type::triangle) continue;
		//if (obj->type == primitive_type::mesh) continue;

		const hit_record hit = obj->intersect(r);

		if (hit.valid && hit.t < closest_so_far && hit.t > 0.001) {
			closest_so_far = hit.t;
			closest_obj = hit.object;
		}
	}

	if (!closest_obj) return hit_record();
	else return hit_record{ closest_so_far, closest_obj };
}

const color world::estimate_direct_lighting(const vec3& wo, const point3& hit_point, const vec3& normal, const material& mat) const {
	// a perfect mirror has a delta distribution which NEE cannot sample
	if (mat.metallic >= 1.0 && mat.roughness <= 1e-4) return world::BLACK;

	const double metallica = std::clamp(mat.metallic, 0.0, 1.0);

	const double diffuse_weight = 1.0 - metallica;

	if (diffuse_weight <= 0.0 || emissive_objects.empty()) return world::BLACK;

	const std::shared_ptr<primitive>& light_source = sample_random_light_source();
	const material* light_mat = light_source->get_material();

	const point3 y = light_source->sample_random_point(); // sample a point on the light
	const vec3 to_light = y - hit_point;

	const double dist = to_light.length();
	const double dist_squared = dist * dist;

	if (dist <= epsilon) return world::BLACK;

	const vec3 light_direction = to_light / dist;
	const double surface_cosine = std::max(0.0, dot(normal, light_direction));

	if (surface_cosine <= 0.0) return world::BLACK;

	// light's cosine
	const vec3 light_normal = light_source->get_normal(y);
	const double light_cosine = std::max(0.0, dot(light_normal, -light_direction));

	if (light_cosine <= 0.0) return world::BLACK;

	// if there are any occluders, we ignore any direct light
	const ray shadow_ray(hit_point + normal * epsilon, light_direction);
	if (find_any_hit(shadow_ray, dist - epsilon)) return world::BLACK;

	// perform the rest of NEE now that there is a direct path
	const color Le = light_mat->emission_color * light_mat->emission_intensity;
	const color fr = material::evaluate_bsdf(wo, light_direction, normal, mat);

	// PDF for the light source
	const double pdf_area = 1.0 / light_source->get_surface_area();
	const double pdf_select = get_light_select_pdf(); // the probability of selecting the light uniformly

	// solid-angle PDF
	const double light_pdf = pdf_select * pdf_area * dist_squared / light_cosine;

	// BSDF PDF for the same direction
	const double specular_probability = mat.get_specular_probability();
	const double bsdf_pdf = material::evaluate_bsdf_pdf(wo, light_direction, normal, mat, specular_probability);

	const double weight_light = utility::power_heuristic(light_pdf, bsdf_pdf);

	// and finally, voila:
	return Le * fr * surface_cosine * weight_light / light_pdf;
}

const color world::estimate_indirect_lighting(const vec3& wo, const ray& incoming_ray, const int depth, 
	const point3& hit_point, const vec3& normal, const material& mat, const color& throughput) const {
	const double metallica = std::clamp(mat.metallic, 0.0, 1.0);
	const double diffuse_weight = 1.0 - metallica;

	const color albedo = mat.albedo;

	// compute the indirect light
	if (metallica >= 1.0 && mat.roughness <= 1e-4) { // perfect mirror branch
		const vec3 incident = incoming_ray.direction();
		const vec3 reflected = incident - 2.0 * dot(incident, normal) * normal;

		if (dot(reflected, normal) <= 0.0) return world::BLACK;

		const color next_throughput = throughput * albedo;

		double rr_compensation = 1.0;
		if (depth >= settings.russian_roulette_depth)
			if (determine_russian_roulette_compensation(next_throughput, rr_compensation)) return world::BLACK;

		const ray scattered(hit_point + normal * epsilon, reflected);
		return albedo * rr_compensation * ray_color(scattered, depth + 1, 0.0, hit_point, true, true, next_throughput);
	}
		
	// targets for sample_bsdf output
	vec3 wi;
	double pdf;

	if (!material::sample_bsdf(wo, normal, mat, wi, pdf)) return world::BLACK;

	const color bsdf = material::evaluate_bsdf(wo, wi, normal, mat);
	const double cosine = std::max(0.0, dot(normal, wi));

	const color bsdf_weight = bsdf * cosine / pdf;
	const color next_throughput = throughput * bsdf_weight;

	double rr_compensation = 1.0;
	if (depth >= settings.russian_roulette_depth)
		if (determine_russian_roulette_compensation(next_throughput, rr_compensation)) return world::BLACK;

	const ray scattered(hit_point + normal * epsilon, wi);
	return bsdf_weight * rr_compensation * ray_color(scattered, depth + 1, pdf, hit_point, true, false, next_throughput);
}

// rr_compensation is the output compensation.
// returns true if this ray is to be terminated, false otherwise
const bool world::determine_russian_roulette_compensation(const color& next_throughput, double& rr_compensation) const {
	const double max_throughput = max_component(next_throughput);
	const double survival_probability = std::clamp(max_throughput, 0.05, 0.95);

	if (utility::random_double64() >= survival_probability) return true;

	rr_compensation = 1.0 / survival_probability;

	return false;
}

color world::ray_color(const ray& r, const int depth, const double previous_bsdf_pdf,
	const point3& previous_point, const bool has_previous_surface, const bool previous_was_delta, const color& throughput) const {

	if (depth >= settings.max_ray_depth) return BLACK;

	hit_record record = intersect_world(r);

	if (!record.object) {
		if (sky && sky->skybox_is_valid()) return sky->get_texture_sky_color(r);
		return color(0.02, 0.15, 0.3);
	}

	const primitive* obj = record.object;
	const material* mat = obj->get_material();

	const color emission = mat->emission_color * mat->emission_intensity;
	if (!emission.near_zero()) {
		// if this is a camera ray or if there was a delta event in which MIS doesn't apply:
		if (!has_previous_surface || previous_was_delta) return emission;

		const double light_pdf = utility::light_pdf_for_hit(get_light_select_pdf(), previous_point, r.origin(), *obj);
		const double weight_bsdf = utility::power_heuristic(previous_bsdf_pdf, light_pdf);

		return emission * weight_bsdf;
	}

	// surface info
	const point3 hit_point = r.point(record.t);
	const vec3 normal = obj->get_normal(record, hit_point);
	const vec3 wo = -unit_vector(r.direction());

	const color direct = estimate_direct_lighting(wo, hit_point, normal, *mat);
	const color indirect = estimate_indirect_lighting(wo, r, depth, hit_point, normal, *mat, throughput);

	return direct + indirect;
}

void world::populate_buffers(std::vector<double>& normal_out, std::vector<double>& depth_out){
	for (int y = 0; y < cam->image_height; y++) {
		for (int x = 0; x < cam->image_width; x++) {
			const auto pixel_center = cam->pixel00_location + cam->pixel_delta_u * x + cam->pixel_delta_v * y;
			const ray r(cam->center, pixel_center - cam->center);
			
			const hit_record record = intersect_world(r);

			const int index = x + (cam->image_width * y);

			const double depth = record.object ? record.t : std::numeric_limits<double>::infinity();
			const vec3 normal = record.object ? record.object->get_normal(r.point(depth)) : vec3();

			normal_out[3 * index] = normal.x;
			normal_out[3 * index + 1] = normal.y;
			normal_out[3 * index + 2] = normal.z;

			depth_out[index] = depth;
		}
	}
}

std::vector<unsigned char>* world::generate_image(thread_pool* pool, bool output) {
	if (old_cam_pos != cam->pixel00_location) {
		pixels.assign(pixels.size(), pixel_statistics{});
		old_cam_pos = cam->pixel00_location;
	}

	auto start = std::chrono::high_resolution_clock::now();

	uint64_t frame_burn = cam->get_accumulation_count() * 12345;
	for (uint64_t i = 0; i < (frame_burn % 100); ++i) {
		utility::random_double64();
	}

	// for multithreading
	const int tile_size = 64;
	const int tiles_x = (cam->image_width + tile_size - 1) / tile_size;
	const int tiles_y = (cam->image_height + tile_size - 1) / tile_size;

	std::vector<std::future<void>> frame_futures;
	frame_futures.reserve(tiles_x * tiles_y);

	// create a pool of tiles to be rendered
	for (int y = 0; y < cam->image_height; y += tile_size) {
		for (int x = 0; x < cam->image_width; x += tile_size) {
			int end_x = std::min(x + tile_size, cam->image_width);
			int end_y = std::min(y + tile_size, cam->image_height);

			frame_futures.emplace_back(pool->enqueue(&world::process_pixel_subsection, this, x, end_x, y, end_y));
		}
	}

	// make sure each thread completes their rows before continuing.
	for (auto& future : frame_futures) future.wait();

	cam->increment_accumulation_count(); // only call once the frame is finished, not every time you update a pixel, dumbass. god damn.
	// well that's rather mean

	/*
	if (!output){
		auto end = std::chrono::high_resolution_clock::now();
		time_for_last_frame = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count() * 1e-9;

		return nullptr;
	}
	*/

	const std::vector<color>& accumulation = cam->get_final_accumulation();
	for (int y = 0; y < cam->image_height; y++) {
		for (int x = 0; x < cam->image_width; x++) {
			const int index = y * cam->image_width + x;
			//const int reverse_index = (cam->image_height - y - 1) * cam->image_width + x, 
			color averaged = accumulation[index] / pixels[index].sample_count;

			// tone-map the pixels so they are all in the same format a monitor expects them to be.
			averaged = aces_filmic(averaged);

			// apply gamma correction
			const float inv_gamma = 1.0 / 2.2;
			float corrected_x = std::clamp(std::pow(static_cast<float>(averaged.x), inv_gamma), 0.0f, 1.0f);
			float corrected_y = std::clamp(std::pow(static_cast<float>(averaged.y), inv_gamma), 0.0f, 1.0f);
			float corrected_z = std::clamp(std::pow(static_cast<float>(averaged.z), inv_gamma), 0.0f, 1.0f);

			framebuffer[3 * index] = static_cast<unsigned char>(255.999 * corrected_x);
			framebuffer[3 * index + 1] = static_cast<unsigned char>(255.999 * corrected_y);
			framebuffer[3 * index + 2] = static_cast<unsigned char>(255.999 * corrected_z);
		}
	}

	auto end = std::chrono::high_resolution_clock::now();
	time_for_last_frame = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count() * 1e-9;

	//if (cam->get_accumulation_count() % 10 == 0) file::save_frame_buffer_progress(framebuffer);

	//std::cout << "Generated framebuffer in " << std::fixed << get_time_for_last_frame() << std::setprecision(9) << '\n';
	return &framebuffer;
}

void world::process_pixel_subsection(int start_x, int end_x, int start_y, int end_y) {
	for (int row = start_y; row < end_y; row++) {
		for (int c = start_x; c < end_x; c++) {
			pixel_statistics& stats = pixels[row * cam->image_width + c];

			// adaptive sampling
			if (stats.converged) continue;

			auto pixel_center = cam->pixel00_location + cam->pixel_delta_u * c + cam->pixel_delta_v * row;
			color average_color(0, 0, 0); // averaging the randomness of ray reflections fixes the jagged edges

			for (int i = 0; i < cam->rays_per_pixel; i++) {
				double offset_u = utility::random_double64() - 0.5;
				double offset_v = utility::random_double64() - 0.5;

				auto sample_point = pixel_center + (cam->pixel_delta_u * offset_u) + (cam->pixel_delta_v * offset_v);

				auto ray_direction = sample_point - cam->center;
				ray r(cam->center, ray_direction);

				average_color += ray_color(r);
			}

			average_color /= cam->rays_per_pixel;
			
			// store pixel stats for adaptive sampling
			stats.add_sample(average_color);
			if (stats.sample_count >= settings.min_samples && stats.sample_count % settings.samples_per_convergence_check == 0) 
				stats.converged = stats.is_converged(settings.absolute_tolerance, settings.relative_tolerance);

			// add this color to the accumulation of each frame so far
			cam->append_accumulation(c, row, average_color);
		}
	}
}