#include "material.h"

#include "cook_torrance.h"
#include "../utility/tangent_frame.h"

#include "../utility/math.h"

// assumes BTDF = 0
// returns the total BSDF for a surface intersection
color material::evaluate_bsdf(const vec3& wo, const vec3& wi, const vec3& normal, const material& mat) {
	// specular BRDF: fs = D * F * V
	// diffuse BRDF: fd = C(1 - m) / PI 
	// BSDF = fd + fs + (BTDF=0). Done.

	tangent_frame frame = create_tangent_frame(normal);

	// unsure whether these are already unit length; safer to assume no
	const vec3 v_local = unit_vector(world_to_tangent(wo, frame));
	const vec3 l_local = unit_vector(world_to_tangent(wi, frame));

	if (v_local.z <= 0.0 || l_local.z <= 0.0) return color();

	const color fd = (mat.albedo * (1.0 - mat.metallic)) / utility::PI;

	// no need to compute the specular BRDF if this material is strictly diffuse
	if (!mat.has_specular_lobe) return fd;

	const vec3 h_local = unit_vector(v_local + l_local); // composite half-angle vector; equivalent to m vec

	const float alpha = std::max(mat.roughness * mat.roughness, 1e-4f);

	const double D = cook_torrance::distribution_ggx(h_local.z, alpha); // h_local.z = ndoth because n is (0,0,1)
	const vec3 F = cook_torrance::fresnel_schlick(dot(v_local, h_local), mat.f0);
	const double V = cook_torrance::visibility_smith_correlated(v_local.z, l_local.z, alpha); // makes fs very simple; thx

	const color fs = D * F * V;

	return fs + fd;
}

double material::evaluate_bsdf_pdf(const vec3& wo, const vec3& wi, const vec3& normal,
	const material& mat, const double specular_probability) {
	const double ndotl = dot(normal, wi);
	const double ndotv = dot(normal, wo);

	if (ndotl <= 0.0 || ndotv <= 0.0) return 0.0;

	const double diffuse_pdf = ndotl / utility::PI;

	const vec3 h = unit_vector(wo + wi);

	const double ndoth = std::max(0.0, dot(normal, h));
	const double vdoth = std::max(0.0, dot(wo, h));

	if (vdoth <= 0.0) return 0.0;

	if (!mat.has_specular_lobe) return ndotl / utility::PI;

	const float alpha = std::max(mat.roughness * mat.roughness, 1e-4f);
	const float alpha2 = alpha * alpha;
	const double denom = (ndoth * ndoth * (alpha2 - 1.0) + 1.0);
	const double D = alpha2 / (utility::PI * denom * denom);

	const double G1 = cook_torrance::smith_g1_ggx(ndotv, alpha);
	
	const double specular_pdf = D * G1 / (4.0 * ndotv);

	return specular_probability * specular_pdf + (1.0 - specular_probability) * diffuse_pdf;
}

bool material::sample_bsdf(const vec3& wo, const vec3& normal, const material& mat, vec3& wi, double& pdf) {
	const double ndotv = dot(normal, wo);
	if (ndotv <= 0.0) {
		pdf = 0.0;
		return false;
	}

	if (!mat.has_specular_lobe) {
		wi = utility::random_cosine_direction(normal);
		pdf = std::max(0.0, dot(normal, wi) / utility::PI);
		return pdf > 0.0;
	}

	// deterimine the lobe selection probability
	const double specular_probability = mat.get_specular_probability();

	const double u1 = utility::random_double64(), u2 = utility::random_double64();
	const double lobe_choice = utility::random_double64();

	tangent_frame frame = create_tangent_frame(normal);

	const double phi = 2.0 * utility::PI * u1;

	if (lobe_choice < specular_probability) { // sample the specular lobe
		const float alpha = std::max(mat.roughness * mat.roughness, 1e-4f);

		const vec3 v_local = world_to_tangent(wo, frame);
		const vec3 h_local = cook_torrance::sample_ggx_vndf(v_local, alpha);
		const vec3 l_local = reflect(-v_local, h_local);

		if (l_local.z <= 0.0) {
			pdf = 0.0;
			return false;
		}

		wi = unit_vector(tangent_to_world(l_local, frame));
	}
	else { // sample the diffuse lobe (using cosine-weighted hemispherical sampling, duh)
		const double cos_theta = std::sqrt(1.0 - u2);
		const double sin_theta = std::sqrt(u2);

		const vec3 wi_local(sin_theta * std::cos(phi), sin_theta * std::sin(phi), cos_theta);
		wi = unit_vector(tangent_to_world(wi_local, frame));
	}

	const double ndotl = dot(normal, wi);
	if (ndotl <= 0.0) {
		pdf = 0.0;
		return false;
	}

	pdf = evaluate_bsdf_pdf(wo, wi, normal, mat, specular_probability);

	return pdf > 0.0;
}