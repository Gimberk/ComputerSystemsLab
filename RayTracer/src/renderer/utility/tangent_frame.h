#pragma once

#include "vec3.h"

// a class for holding the vectors related to the tangent or local space of a specific point intersection of a vector
struct tangent_frame {
	vec3 tangent, bitangent, normal;
};

tangent_frame create_tangent_frame(const vec3& n) {
	const vec3 normal = unit_vector(n);

	const vec3 up = std::abs(normal.y) < 0.999 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
	const vec3 tangent = unit_vector(cross(up, normal));

	return { tangent, cross(normal, tangent), normal };
}

vec3 world_to_tangent(const vec3& u, const tangent_frame& frame) {
	return vec3(dot(u, frame.tangent), dot(u, frame.bitangent), dot(u, frame.normal));
}

vec3 tangent_to_world(const vec3& u, const tangent_frame& frame) {
	return u.x * frame.tangent + u.y * frame.bitangent + u.z * frame.normal;
}