#pragma once

#include "../utility/color.h"

class material {
public:
	color albedo;

	double metallic;
	double f0;
	float roughness;

	vec3 emission_color;
	double emission_intensity;

	material(color c) : 
		albedo(c), metallic(0), roughness(0), f0(0), emission_intensity(0), emission_color() {}

	material(color c, double metallic, float roughness, double f0) :
		albedo(c), metallic(metallic), roughness(roughness), f0(f0), emission_intensity(0), emission_color() {}
	material(color c, color emission_color, double emission_intensity) : 
		albedo(c), emission_color(emission_color), emission_intensity(emission_intensity), metallic(0), roughness(0), f0(0) {}

public:
	static color evaluate_bsdf(const vec3& wo, const vec3& wi, const vec3& normal, const material& mat);
	
	static double evaluate_bsdf_pdf(const vec3& wo, const vec3& wi, const vec3& normal,
		const material& mat, const double specular_probability);

	static bool sample_bsdf(const vec3& wo, const vec3& normal, const material& mat, vec3& wi, double& pdf);
};

inline color get_null_mat() { return color(1, 0.294, 0.741); }