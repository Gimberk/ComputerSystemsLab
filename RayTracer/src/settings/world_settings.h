#pragma once

#include "../utility/vec3.h"
#include "../utility/color.h"

#include "settings.h"

struct world_settings :  settings {
    // russian roulette settings
    int russian_roulette_depth = -1; // min depth before rr activation

    int max_ray_depth = -1;          // legacy use only
    color sun_color;
    vec3 sun_direction;

    const bool is_valid() const override {
        return (russian_roulette_depth > 0 && russian_roulette_depth < max_ray_depth) && max_ray_depth > 0;
    }
};