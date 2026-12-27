#include "cook_torrance.h"

vec3 cook_torrance::sample_ggx_vndf(const vec3& v, const float alpha) {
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

vec3 cook_torrance::fresnel_schlick(const double cos_vh, const vec3& f0) {
	const double x = std::clamp(1.0 - cos_vh, 0.0, 1.0);
	const double x2 = x * x;
	return f0 + (1.0 - f0) * (x2 * x2 * x); // doing x * x * x * x * x is faster than pow(x,5) cuz function call overhead
}

double cook_torrance::distribution_ggx(const double ndoth, const double alpha) {
	const double a2 = alpha * alpha;
	const double ndoth2 = ndoth * ndoth;
	const double denom = (ndoth2 * (a2 - 1.0) + 1.0);

	return a2 / (PI * denom * denom);
}

double cook_torrance::smith_g1_ggx(const double ndotx, const double alpha) {
	const double a2 = alpha * alpha;
	const double ndotx2 = ndotx * ndotx;

	return 2.0 * ndotx / (ndotx + std::sqrt(a2 + (1.0 - a2) * ndotx2));
}

double cook_torrance::visibility_smith_correlated(const double ndotv, const double ndotl, const double alpha) {
	const double a2 = alpha * alpha;
	const double GGXV = ndotl * std::sqrt(ndotv * ndotv * (1.0 - a2) + a2);
	const double GGXL = ndotv * std::sqrt(ndotl * ndotl * (1.0 - a2) + a2);

	return 0.5 / (GGXV + GGXL);
}

vec3 cook_torrance::evaluate_ggx_brdf(const vec3& v, const vec3& l, const vec3& n, const float alpha, const vec3& f0) {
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

double cook_torrance::pdf_ggx_vndf(const vec3& v, const vec3& m, const vec3& n, const double alpha) {
	const double ndotv = dot(n, v);
	const double vdoth = dot(n, m);

	if (ndotv <= 0.0 || vdoth <= 0.0) return 0.0;

	const double D = distribution_ggx(std::max(0.0, dot(n, m)), alpha);
	const double g1 = smith_g1_ggx(ndotv, alpha);

	return D * g1 / (4.0 * ndotv);
}