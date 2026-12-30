#pragma once

#include "../utility/vec3.h"
#include "../utility/random.h"

class cook_torrance {
public:
	// GGX Visible Normal Distribution Function. It's fancy terms for: find me a microfacet normal given this roughness value.
	// follows Heitz (2018): https://jcgt.org/published/0007/04/01/paper.pdf, assuming only isotropic surfaces
	// assumes z-positive is up, so switch up your incoming vector if that is inconsistent
	static vec3 sample_ggx_vndf(const vec3& v, const float alpha);

	// you know how water look different depending on the angle? well, this handles the fresnel effect (for metals as well)
	// cos_vh should just be dot(v, h)
	static vec3 fresnel_schlick(const double cos_vh, const vec3& f0);

	// estimates the concentration of microfacets aligned with H
	static double distribution_ggx(const double ndoth, const double alpha);

	// not necessary since we used the visibility smith function, but it's gonna stay anyways
	static double smith_g1_ggx(const double ndotx, const double alpha);

	// this cancels the denominator out of the cook-torrance GGX BRDF formula, so we can just do D * F * V, where this function is V
	static double visibility_smith_correlated(const double ndotv, const double ndotl, const double alpha);

	/*
	Parameters:
		v:		incoming ray-vector
		l:		v reflected across the microfacet normal
		n:		mAcroscopic surface normal
		alpha:	roughness^2, clamped
		f0:		"surface's specular reflectance at normal incidence" - gemini
	*/
	static vec3 evaluate_ggx_brdf(const vec3& v, const vec3& l, const vec3& n, const float alpha, const vec3& f0);

	static double pdf_ggx_vndf(const vec3& v, const vec3& m, const vec3& n, const double alpha);
};