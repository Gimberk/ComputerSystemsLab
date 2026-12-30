#pragma once

#include "settings.h"

struct atrous_settings : settings {
    float c_phi = -1, n_phi = -1, d_phi = -1;
    int image_width = -1, image_height = -1;
    int pass_count = -1;

    const bool is_valid() const override {
        return c_phi >= 0 && n_phi >= 0 && d_phi >= 0 &&
            image_width > 0 && image_height > 0 && pass_count >= 0;
    }
};