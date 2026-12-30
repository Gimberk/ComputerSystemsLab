#pragma once

#include "color.h"

struct pixel_statistics {
	unsigned int sample_count = 0;

	color mean = color();

	// sum of squared differences from the running mean
	double m2_r = 0.0, m2_b = 0.0, m2_g = 0.0;

	bool converged = false;

	void add_sample(const color& sample) {
		sample_count++;

		const double delta_r = sample.x - mean.x;
		mean.x += delta_r / sample_count;
		const double delta_r2 = sample.x - mean.x;
		m2_r += delta_r * delta_r2;

		const double delta_g = sample.y - mean.y;
		mean.y += delta_g / sample_count;
		const double delta_g2 = sample.y - mean.y;
		m2_g += delta_g * delta_g2;

		const double delta_b = sample.z - mean.z;
		mean.z += delta_b / sample_count;
		const double delta_b2 = sample.z - mean.z;
		m2_b += delta_b * delta_b2;
	}

	const bool is_converged(const double absolute_tolerance, const double relative_tolerance) const {
		if (sample_count < 2) return false;

		const double n = static_cast<double>(sample_count);

		// standard error
		const double se_r = std::sqrt((m2_r / (n - 1.0)) / n);
		const double se_g = std::sqrt((m2_g / (n - 1.0)) / n);
		const double se_b = std::sqrt((m2_b / (n - 1.0)) / n);

		constexpr double confidence_factor = 1.96;

		const bool red_ok   = confidence_factor * se_r <= absolute_tolerance + relative_tolerance * std::abs(mean.x);
		const bool green_ok = confidence_factor * se_g <= absolute_tolerance + relative_tolerance * std::abs(mean.y);
		const bool blue_ok  = confidence_factor * se_b <= absolute_tolerance + relative_tolerance * std::abs(mean.z);

		return red_ok && green_ok && blue_ok;
	}
};