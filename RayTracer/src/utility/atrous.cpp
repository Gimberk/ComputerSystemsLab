#include "atrous.h"

#include "color.h"
#include <algorithm>

// TODO: Account for grazing angles (i.e. depths buffer)
void atrous::atrous_pass(const int step_size, const atrous_settings& settings, 
                        std::vector<unsigned char>& framebuffer,
                        const std::vector<double>& normals,
                        const std::vector<double>& depths){
    std::vector<unsigned char> temp_buffer(settings.image_width * settings.image_height * 3);

    for (int y = 0; y < settings.image_height; y++){
        for (int x = 0; x < settings.image_width; x++){
            color sum_color;
            float sum_weight = 0;

            const int index = (y * settings.image_width + x) * 3; // unsigned char, rgb, 3 bytes per pixel
            const color c(framebuffer[index], framebuffer[index+1], framebuffer[index+2]);
            const vec3 n(normals[index], normals[index+1], normals[index+2]);
            const double d = depths[index];

            for (int ky = -2; ky <= 2; ky++){
                for (int kx = -2; kx <= 2; kx++){
                    const int sample_x = std::clamp(x + kx * step_size, 0, settings.image_width - 1);
                    const int sample_y = std::clamp(y + ky * step_size, 0, settings.image_height - 1);
                    const int sample_idx = sample_y * settings.image_width + sample_x; // unsigned char, rgb, 3 bytes per pixel
                    const int scaled_sample_idx = sample_idx * 3;

                    const color c_tmp(framebuffer[scaled_sample_idx], framebuffer[scaled_sample_idx + 1], framebuffer[scaled_sample_idx + 2]);
                    const vec3 n_tmp(normals[scaled_sample_idx], normals[scaled_sample_idx + 1], normals[scaled_sample_idx + 2]);
                    const double d_tmp = depths[sample_idx];

                    // color
                    const vec3 c_diff = c - c_tmp;
                    const double c_dist = c_diff.length_squared();
                    const double c_weight = std::min(std::exp(-c_dist / settings.c_phi), 1.0);

                    // normal
                    const vec3 n_diff = n - n_tmp;
                    const double n_dist = std::max(n_diff.length_squared() / (step_size * step_size), 0.0);
                    const double n_weight = std::min(std::exp(-n_dist / settings.n_phi), 1.0);

                    // depth
                    const double d_diff = d - d_tmp;
                    const double d_dist = d_diff * d_diff;
                    const double d_weight = std::min(std::exp(-d_dist / settings.d_phi), 1.0);

                    const double spatial_weight = kernel[ky + 2] * kernel[kx + 2];
                    const double total_weight = c_weight * n_weight * d_weight * spatial_weight;

                    sum_color += c_tmp * total_weight;
                    sum_weight += total_weight;
                }
            }

            const int idx = (y * settings.image_width + x) * 3;
            const color col = sum_weight > 0.0 ? sum_color / sum_weight : c;

            temp_buffer[idx] = col.x;
            temp_buffer[idx + 1] = col.y;
            temp_buffer[idx + 2] = col.z;
        }
    }

    std::swap(framebuffer, temp_buffer);
}