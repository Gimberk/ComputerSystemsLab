#include "atrous.h"

#include <algorithm>

// TODO: Account for grazing angles (i.e. depths buffer)
void atrous::atrous_pass(const int step_size, const std::shared_ptr<render_settings> settings,
                        std::vector<color>& framebuffer,
                        const std::vector<double>& normals,
                        const std::vector<double>& depths){
    const int width = settings->get_image_width(), height = settings->get_image_height();

    const double effective_c_phi = settings->atrous_c_phi / static_cast<double>(step_size);

    std::vector<color> temp_buffer(width * height);

    for (int y = 0; y < height; y++){
        for (int x = 0; x < width; x++){
            color sum_color;
            double sum_weight = 0;

            const int index = y * settings->get_image_width() + x;
            const int scaled_index = index * 3; // unsigned char, rgb, 3 bytes per pixel

            const color c(framebuffer[index]);
            const vec3 n(normals[scaled_index], normals[scaled_index +1], normals[scaled_index +2]);

            const double d = depths[index];

            // protect the skybox! if the distance is infinity (no intersections), then no blurring needs to occur at all
            if (std::isinf(d)) {
                temp_buffer[index] = c;
                continue;
            }

            for (int ky = -2; ky <= 2; ky++){
                for (int kx = -2; kx <= 2; kx++){
                    const int sample_x = std::clamp(x + kx * step_size, 0, width - 1);
                    const int sample_y = std::clamp(y + ky * step_size, 0, height - 1);
                    const int sample_idx = sample_y * width + sample_x; // unsigned char, rgb, 3 bytes per pixel
                    const int scaled_sample_idx = sample_idx * 3;

                    const color c_tmp(framebuffer[sample_idx]);
                    const vec3 n_tmp(normals[scaled_sample_idx], normals[scaled_sample_idx + 1], normals[scaled_sample_idx + 2]);
                    const double d_tmp = depths[sample_idx];

                    // color
                    const vec3 c_diff = c - c_tmp;
                    const double c_dist = c_diff.length_squared();
                    const double c_weight = std::exp(-c_dist / (effective_c_phi * effective_c_phi));

                    // normal
                    const vec3 n_diff = n - n_tmp;
                    const double n_dist = n_diff.length_squared();
                    const double n_weight = std::exp(-n_dist / settings->atrous_n_phi);

                    // depth
                    double d_weight = 0.0;
                    if (std::isfinite(d) && std::isfinite(d_tmp)) {
                        const double d_diff = d - d_tmp;
                        const double d_dist = d_diff * d_diff;

                        d_weight = std::exp(-d_dist / settings->atrous_d_phi);
                    }

                    const double spatial_weight = kernel[ky + 2] * kernel[kx + 2];
                    const double total_weight = spatial_weight * c_weight * d_weight * n_weight;

                    sum_color += c_tmp * total_weight;
                    sum_weight += total_weight;
                }
            }

            const color col = sum_weight > 0.0 ? sum_color / sum_weight : c;

            temp_buffer[index] = col;
        }
    }

    std::swap(framebuffer, temp_buffer);
}