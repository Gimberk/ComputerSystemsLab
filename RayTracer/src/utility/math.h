#pragma once

#include "random.h"
#include "vec3.h"

#include "../hittables/primitives/Primitive.h"

namespace utility {
	inline double light_pdf_for_hit(const double light_pdf_select, const point3& previous_point, 
		const point3& light_hit, const primitive& light) {
		const vec3 to_light = light_hit - previous_point;
		const double dist_squared = to_light.length_squared();
		const double dist = std::sqrt(dist_squared);
		const vec3 direction = to_light / dist; // create a unit_vector for dir

		const vec3 light_normal = light.get_normal(light_hit);
		const double light_cosine = std::abs(dot(light_normal, -direction));

		if (light_cosine <= 1e-8) return 0.0;

		const double pdf_area = 1.0 / light.get_surface_area();

		return light_pdf_select * pdf_area * dist_squared / light_cosine;
	}

	inline vec3 random_unit_vector() {
		const double u = random_double64(), v = random_double64();

		// generate a random spherical coordinate
		const double z = 1.0 - 2.0 * u;
		const double r = std::sqrt(std::max(0.0, 1.0 - z * z));
		const double theta = 2.0 * PI * v;

		return vec3(r * std::cos(theta), r * std::sin(theta), z);
	}

	inline vec3 random_cosine_direction(const vec3& normal) {
		const double r1 = random_double64();
		const double r2 = random_double64();

		const double theta = 2.0 * PI * r1;

		const double z = std::sqrt(1.0 - r2);
		const double radius = std::sqrt(r2);

		const double x = radius * std::cos(theta);
		const double y = radius * std::sin(theta);

		const vec3 w = normal;

		const vec3 a = (std::abs(w.x) > 0.9) ? vec3(0, 1, 0) : vec3(1, 0, 0);

		const vec3 u = unit_vector(cross(a, w));
		const vec3 v = cross(u, w);

		return u * x + v * y + w * z;
	}

	/*
		chosen MIS weighting strategy: https://64.github.io/multiple-importance-sampling/
		this provides more weight to the sample that was more likely to generate (i.e. either direct or indirect lighting)
	*/
	inline double power_heuristic(const double pdf_a, const double pdf_b) {
		const double a = pdf_a * pdf_a, b = pdf_b * pdf_b;
		const double sum = a + b;

		return sum > 0.0 ? a / sum : 0.0;
	}

	// GGX Visible Normal Distribution Function. It's fancy terms for: find me a microfacet normal given this roughness value.
	// follows Heitz (2018): https://jcgt.org/published/0007/04/01/paper.pdf, assuming only isotropic surfaces
	// assumes z-positive is up, so switch up your incoming vector if that is inconsistent
	inline vec3 sample_GGX_VNDF(const vec3& v, const float alpha) {
		const float u1 = utility::random_float32(), u2 = utility::random_float32();

		const vec3 vh = unit_vector(vec3(alpha * v.x, alpha * v.y, v.z)); // hemisphere space vector
		const vec3 vo = vec3(vh.x, vh.y, 0.0); // orthonormal vector

		// orthonormal basis
		const float len_sq = dot(vo, vo);
		const vec3 t1 = len_sq > 0.0 ? vec3(-vh.y, vh.x, 0.0) / std::sqrt(len_sq) : vec3(1.0, 0.0, 0.0);
		const vec3 t2 = cross(vh, t1);

		// sample projected hemispherical area (i think that's what's going on. trust me :|)
		const float r = std::sqrt(u1);
		const float phi = 2.0f * PI * u2;
		const float T1 = r * std::cos(phi);
		float T2 = r * std::sin(phi);
		const float s = 0.5 * (1.0f + vh.z);
		T2 = (1.0f - s) * std::sqrt(1.0f - T1 * T1) + s * T2;

		// you can guess this one... it's the random normal vector reprojected onto the hemisphere
		const vec3 nh = T1 * t1 + T2 * t2 + std::sqrt(std::max(0.0f, 1.0f - T1 * T1 - T2 * T2)) * vh;

		return unit_vector(vec3(alpha * nh.x, alpha * nh.y, std::max(0.0, nh.z)));
	}

	// you know how water look different depending on the angle? well, this handles the fresnel effect (for metals as well)
	// cos_vh should just be dot(v, h)
	const vec3 fresnel_schlick(const double cos_vh, const vec3& f0) {
		const double x = std::clamp(1.0 - cos_vh, 0.0, 1.0);
		const double x2 = x * x;
		return f0 + (1.0 - f0) * (x2 * x2 * x); // doing x * x * x * x * x is faster than pow(x,5) cuz function call overhead
	}

	// estimates the concentration of microfacets aligned with H
	double distribution_ggx(const double ndoth, const double alpha) {
		const double a2 = alpha * alpha;
		const double ndoth2 = ndoth * ndoth;
		const double denom = (ndoth2 * (a2 - 1.0) + 1.0);
		
		return a2 / (PI * denom * denom);
	}

	// not necessary since we used the visibility smith function, but it's gonna stay anyways
	double smith_g1_ggx(const double ndotx, const double alpha) {
		const double a2 = alpha * alpha;
		const double ndotx2 = ndotx * ndotx;

		return 2.0 * ndotx / (ndotx + std::sqrt(a2 + (1.0 - a2) * ndotx2));
	}

	// this cancels the denominator out of the cook-torrance GGX BRDF formula, so we can just do D * F * V, where this function is V
	double visibility_smith_correlated(const double ndotv, const double ndotl, const double alpha) {
		const double a2 = alpha * alpha;
		const double GGXV = ndotl * std::sqrt(ndotv * ndotv * (1.0 - a2) + a2);
		const double GGXL = ndotv * std::sqrt(ndotl * ndotl * (1.0 - a2) + a2);

		return 0.5 / (GGXV + GGXL);
	}

	/*
	Parameters:
		v:		incoming ray-vector
		l:		light ray-vector
		n:		mAcroscopic surface normal
		alpha:	roughness^2, clamped 
		f0:		"surface's specular reflectance at normal incidence" - gemini
	*/ 
	inline vec3 evaluate_ggx_brdf(const vec3& v, const vec3& l, const vec3& n, const float alpha, const vec3& f0) {
		const double ndotv = dot(n, v);
		const double ndotl = dot(n, l);

		if (ndotv <= 0.0 || ndotl <= 0.0) return vec3();

		// halfway vector
		const vec3 h = unit_vector(v + l);

		const double ndoth = std::max(0.0, dot(n, h));
		const double vdoth = std::max(0.0, dot(v, h));

		const double D = distribution_ggx(ndoth, alpha);
		const double V = visibility_smith_correlated(ndotv, ndotl, alpha);
		const vec3 F = fresnel_schlick(vdoth, f0);

		return F * (D * V);
	}
}