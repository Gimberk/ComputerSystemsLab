#pragma once

#include <vector>

#include "color.h"
#include "../settings/atrous_settings.h"

class atrous{
public:
    inline static constexpr float kernel[5] = {1/16.0, 1/4.0, 3/8.0, 1/4.0, 1/16.0};

    // modifies the inputed framebuffer
    static void atrous_pass(const int step_size, const atrous_settings& settings, 
                            std::vector<color>& framebuffer,
                            const std::vector<double>& normals,
                            const std::vector<double>& depths);
};