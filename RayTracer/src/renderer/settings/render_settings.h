#pragma once

#include "../utility/vec3.h"
#include "../utility/color.h"

#include "settings.h"

struct render_settings : settings {
    double aspect_ratio = 16.0 / 9.0;

    // russian roulette settings
    int russian_roulette_depth = -1; // min depth before rr activation

    // adaptive sampling
    float absolute_tolerance = -1.0f, relative_tolerance = -1.0f;
    int min_samples = -1, samples_per_convergence_check = -1;

    std::atomic<bool> reset_accumulation{ false };
    std::atomic<bool> imgui_reset_accumulation{ false };
    std::atomic<bool> save_render{ false };

    float atrous_c_phi = -1.0f, atrous_n_phi = -1.0f, atrous_d_phi = -1.0f;
    int atrous_pass_count = -1;

    bool environment_enabled = true;
    float environment_intensity = 1.0f;

    int width = 600, height = 337;

    bool use_mis = true;
    bool use_nee = true;

    bool use_bvh = true, use_simd = true;

    int tile_size = 64;

    bool reserve_ui_thread = true;

    int maximum_worker_count = 6;
    int worker_count = 6;

    bool direct_lighting = true, indirect_lighting = true;

    float exposure = 1.0f;

    int debug_mode = 0;

    bool tone_mapping = true;
    bool show_bvh = false;
    bool show_lights = false;
    bool show_samples = false;
    bool multithreading = true;
    bool auto_save = true;
    bool denoising_enabled = true;

    std::string output_filename = "no";

    int max_ray_depth = -1;

    int accumulation_target = 1000;
    int thread_count = 6;

    int samples_per_pixel;

    bool adaptive_sampling = true;
    bool denoising = true;

    bool running = false;

    const bool is_valid() const override {
        return (russian_roulette_depth > 0 && russian_roulette_depth < max_ray_depth) && max_ray_depth > 0 &&
            relative_tolerance >= 0 && absolute_tolerance >= 0 && min_samples >= 0 && samples_per_convergence_check > 0
            && image_height > 0 && image_width > 0;
    }

    const int get_image_height() const { return image_height; }

    const int get_image_width() const { return image_width; }

    void set_image_width(const int width) {
        if (aspect_ratio < 0) {
            std::cerr << "WTF do you want me to do with a negative aspect ratio?" << '\n';
            return;
        }

        image_width = width;
        image_height = width / aspect_ratio;
    }

private:
    int image_height = -1, image_width = -1;
};