#pragma once

#include "../utility/color.h"

class material {
public:
	color albedo;
	color f0;

	double metallic;
	float roughness;

	bool has_specular_lobe;

	vec3 emission_color;
	double emission_intensity;

	material(color c) : 
		albedo(c), metallic(0), roughness(0.7), f0(), has_specular_lobe(false), emission_intensity(0), emission_color() {}

	material(color c, double metallic, float roughness, color f0) :
		albedo(c), metallic(metallic), roughness(roughness), f0(f0), has_specular_lobe(true), emission_intensity(0), emission_color() {}
	material(color c, color emission_color, double emission_intensity) : 
		albedo(c), emission_color(emission_color), emission_intensity(emission_intensity), 
		metallic(0), roughness(0), f0(), has_specular_lobe(true) {}

public:
	const double get_specular_probability() const { return std::clamp(metallic, 0.05, 0.95); }

	static color evaluate_bsdf(const vec3& wo, const vec3& wi, const vec3& normal, const material& mat);
	
	static double evaluate_bsdf_pdf(const vec3& wo, const vec3& wi, const vec3& normal,
		const material& mat, const double specular_probability);

	static bool sample_bsdf(const vec3& wo, const vec3& normal, const material& mat, vec3& wi, double& pdf);
};

inline color get_null_mat() { return color(1, 0.294, 0.741); }