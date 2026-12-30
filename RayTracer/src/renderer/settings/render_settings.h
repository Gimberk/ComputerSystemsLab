#pragma once

#include "../utility/vec3.h"
#include "../utility/color.h"

#include "settings.h"

struct render_settings : settings {
    // russian roulette settings
    int russian_roulette_depth = -1; // min depth before rr activation

    // adaptive sampling
    double absolute_tolerance = -1, relative_tolerance = -1;
    int min_samples = -1, samples_per_convergence_check = -1;

    int max_ray_depth = -1;

    int accumulation_target = 1000;
    int thread_count = 6;

    bool adaptive_sampling = true;
    bool denoising = true;

    const bool is_valid() const override {
        return (russian_roulette_depth > 0 && russian_roulette_depth < max_ray_depth) && max_ray_depth > 0 &&
            relative_tolerance >= 0 && absolute_tolerance >= 0 && min_samples >= 0 && samples_per_convergence_check > 0;
    }
};