#pragma once

#include "../utility/color.h"

class material {
public:
	color albedo;

	double metallic;
	float roughness;
	double f0;

	vec3 emission_color;
	double emission_intensity;

	material(color c) : 
		albedo(c), metallic(0), roughness(0), f0(0), emission_intensity(0), emission_color() {}

	material(color c, double metallic, float roughness, double f0) :
		albedo(c), metallic(metallic), roughness(roughness), f0(f0), emission_intensity(0), emission_color() {}
	material(color c, color emission_color, double emission_intensity) : 
		albedo(c), emission_color(emission_color), emission_intensity(emission_intensity), metallic(0), roughness(0), f0(0) {}
};

inline color get_null_mat() { return color(1, 0.294, 0.741); }