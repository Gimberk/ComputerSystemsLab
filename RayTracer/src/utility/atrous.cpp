#include "atrous.h"

#include "color.h"
#include <algorithm>

// TODO: Account for grazing angles (i.e. depths buffer)
void atrous::atrous_pass(const int step_size, const atrous_settings& settings, 
                        std::vector<unsigned char>& framebuffer,
                        const std::vector<double>& normals,
                        const std::vector<double>& depths){
    for (int y = 0; y < settings.image_height; y++){
        for (int x = 0; x < settings.image_width; x++){
            color sum_color;
            float sum_weight = 0;

            const int index = (y * settings.image_width + x) * 3; // unsigned char, rgb, 3 bytes per pixel
            color c(framebuffer[index], framebuffer[index+1], framebuffer[index+2]);
            vec3 n(normals[index], normals[index+1], normals[index+2]);
            double d = depths[index];

            for (int ky = -2; ky <= 2; ky++){
                for (int kx = -2; kx <= 2; kx++){
                    const int sample_x = std::clamp(x + kx * step_size, 0, settings.image_width - 1);
                    const int sample_y = std::clamp(y + ky * step_size, 0, settings.image_height - 1);

                    vec3 c_tmp;
                }
            }
        }
    }
}