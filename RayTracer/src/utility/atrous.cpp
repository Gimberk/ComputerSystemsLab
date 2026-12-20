#include "atrous.h"

#include "color.h"
#include <algorithm>

// TODO: Account for grazing angles (i.e. depths buffer)
void atrous::atrous_pass(const int step_size, const atrous_settings& settings, 
                        std::vector<unsigned char>& framebuffer,
                        const std::vector<double>& normals,
                        const std::vector<double>& depths){
    const int width = settings.image_width, height = settings.image_height;

    const double effective_c_phi = settings.c_phi / static_cast<double>(step_size);

    std::vector<unsigned char> temp_buffer(width * height * 3);

    for (int y = 0; y < height; y++){
        for (int x = 0; x < width; x++){
            color sum_color;
            float sum_weight = 0;

            const int index = y * settings.image_width + x;
            const int scaled_index = index * 3; // unsigned char, rgb, 3 bytes per pixel
            const color c(framebuffer[scaled_index], framebuffer[scaled_index +1], framebuffer[scaled_index +2]);
            const vec3 n(normals[scaled_index], normals[scaled_index +1], normals[scaled_index +2]);

            const double d = depths[index];

            // protect the skybox! if the distance is infinity (no intersections), then no blurring needs to occur at all
            if (std::isinf(d)) {
                temp_buffer[scaled_index] = c.x;
                temp_buffer[scaled_index + 1] = c.y;
                temp_buffer[scaled_index + 2] = c.z;

                continue;
            }

            for (int ky = -2; ky <= 2; ky++){
                for (int kx = -2; kx <= 2; kx++){
                    const int sample_x = std::clamp(x + kx * step_size, 0, width - 1);
                    const int sample_y = std::clamp(y + ky * step_size, 0, height - 1);
                    const int sample_idx = sample_y * width + sample_x; // unsigned char, rgb, 3 bytes per pixel
                    const int scaled_sample_idx = sample_idx * 3;

                    const color c_tmp(framebuffer[scaled_sample_idx], framebuffer[scaled_sample_idx + 1], framebuffer[scaled_sample_idx + 2]);
                    const vec3 n_tmp(normals[scaled_sample_idx], normals[scaled_sample_idx + 1], normals[scaled_sample_idx + 2]);
                    const double d_tmp = depths[sample_idx];

                    // color
                    const vec3 c_diff = c - c_tmp;
                    const double c_dist = c_diff.length_squared() / (255.0 * 255.0);
                    const double c_weight = std::min(std::exp(-c_dist / effective_c_phi), 1.0);

                    // normal
                    const vec3 n_diff = n - n_tmp;
                    const double n_dist = n_diff.length_squared();
                    const double n_weight = std::min(std::exp(-n_dist / settings.n_phi), 1.0);

                    // depth
                    double d_weight = 0.0;

                    const bool center_valid = std::isfinite(d);
                    const bool sample_valid = std::isfinite(d_tmp);

                    if (center_valid && sample_valid) {
                        const double d_diff = d - d_tmp;
                        const double d_dist = d_diff * d_diff;

                        d_weight = std::min(std::exp(-d_dist / settings.d_phi), 1.0);
                    }
                    else if (!center_valid && !sample_valid) d_weight = 1.0;

                    const double spatial_weight = kernel[ky + 2] * kernel[kx + 2];
                    const double total_weight = spatial_weight * c_weight * d_weight * n_weight;

                    sum_color += c_tmp * total_weight;
                    sum_weight += total_weight;
                }
            }

            const color col = sum_weight > 0.0 ? sum_color / sum_weight : c;

            temp_buffer[scaled_index] = col.x;
            temp_buffer[scaled_index + 1] = col.y;
            temp_buffer[scaled_index + 2] = col.z;
        }
    }

    std::swap(framebuffer, temp_buffer);
}