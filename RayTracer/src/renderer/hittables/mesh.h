#pragma once

#include <memory>
#include <vector>

#include "primitives/Primitive.h"
#include "primitives/triangle.h"

#include "aabb.h"
#include "../utility/bvh.h"

class mesh : public primitive {
public:
	mesh(const mesh&) = delete;
	mesh& operator=(const mesh&) = delete;

	mesh(const std::vector<std::shared_ptr<triangle>>& tris, std::unique_ptr<material> mat, 
		const bool use_acceleration, const bool use_one_layer_acceleration);

	const hit_record intersect(const ray& r) override;

	const vec3 get_normal(const point3& hit_point) const override;

	const vec3 get_normal(const hit_record& record, const point3& hit_point) const override;

	const double get_surface_area() const override { return total_area; };
	
	const point3 sample_random_point() const override;

	const aabb compute_bounds() const;

	bool use_acceleration = true;
	bool use_one_layer_acceleration = true;

private:
	const hit_record legacy_intersection(const ray& r) const;

private:
	double total_area;

	std::vector<double> cdf; // cumulative distribution function
	std::vector<std::shared_ptr<triangle>> tris;

	const aabb bounding_box;

	bvh acceleration;
};